/**
  ******************************************************************************
  * @file    bsp_led.c
  * @brief   Board mapping for all on-board LEDs (status, RGB, backlight).
  *          Owns the LedState/RgbLedState instances and the HAL writebacks.
  *
  *          See bsp_led.h for the inventory.
  ******************************************************************************
  */
#include "bsp_led.h"
#include "main.h"
#include "stm32u5xx_hal.h"
#include "lptim.h"
#include "tim.h"

/* ===========================================================================
 *                  Per-LED config + state (caller-owned)
 * =========================================================================*/

/* LPTIM auto-reload value used by both LPTIM2 and LPTIM3 (set in lptim.c). */
#define BSP_LED_LPTIM_PERIOD  65535U

/* Compile-time configs --------------------------------------------------- */

static const LedConfig kLedConfig_Digital_ActiveHigh = {
    .output_type        = LED_OUTPUT_DIGITAL,
    .active_polarity    = 1U,
    .max_brightness_pct = 100U,
    .update_interval_ms = 0U,
};

/* Backlight: TIM1_CH3N PWM on PB1. */
static const LedConfig kLedConfig_Backlight_PWM = {
    .output_type        = LED_OUTPUT_PWM,
    .active_polarity    = 1U,
    .max_brightness_pct = 100U,
    .update_interval_ms = 20U,
};

static const RgbLedConfig kRgbLedConfig_PowerLed = {
    .ch = {
        [LED_CH_R] = { .output_type = LED_OUTPUT_PWM, .active_polarity = 0U,
                        .max_brightness_pct = 100U, .update_interval_ms = 20U },
        [LED_CH_G] = { .output_type = LED_OUTPUT_PWM, .active_polarity = 0U,
                        .max_brightness_pct = 100U, .update_interval_ms = 20U },
        [LED_CH_B] = { .output_type = LED_OUTPUT_PWM, .active_polarity = 0U,
                        .max_brightness_pct = 100U, .update_interval_ms = 20U },
    },
};

/* Runtime state ---------------------------------------------------------- */

static LedState     s_led_state[BSP_LED_DIGITAL_COUNT];
static RgbLedState  s_rgb_state;

/* GPIO descriptor (status LEDs + backlight config owner) ----------------- */

typedef struct {
    GPIO_TypeDef*    port;
    uint16_t         pin;
    const LedConfig* config;
} BspGpioLed;

#if defined(LED_GREEN_GPIO_Port) && defined(LED_GREEN_Pin)
#define BSP_LED_GREEN_PORT_COMPAT   LED_GREEN_GPIO_Port
#define BSP_LED_GREEN_PIN_COMPAT    LED_GREEN_Pin
#else
#define BSP_LED_GREEN_PORT_COMPAT   NULL
#define BSP_LED_GREEN_PIN_COMPAT    0U
#endif

#if defined(LED_YELLOW_GPIO_Port) && defined(LED_YELLOW_Pin)
#define BSP_LED_YELLOW_PORT_COMPAT  LED_YELLOW_GPIO_Port
#define BSP_LED_YELLOW_PIN_COMPAT   LED_YELLOW_Pin
#else
#define BSP_LED_YELLOW_PORT_COMPAT  NULL
#define BSP_LED_YELLOW_PIN_COMPAT   0U
#endif

#if defined(LED_RED_GPIO_Port) && defined(LED_RED_Pin)
#define BSP_LED_RED_PORT_COMPAT     LED_RED_GPIO_Port
#define BSP_LED_RED_PIN_COMPAT      LED_RED_Pin
#else
#define BSP_LED_RED_PORT_COMPAT     NULL
#define BSP_LED_RED_PIN_COMPAT      0U
#endif

#if defined(LED_BLUE_GPIO_Port) && defined(LED_BLUE_Pin)
#define BSP_LED_BLUE_PORT_COMPAT    LED_BLUE_GPIO_Port
#define BSP_LED_BLUE_PIN_COMPAT     LED_BLUE_Pin
#else
#define BSP_LED_BLUE_PORT_COMPAT    NULL
#define BSP_LED_BLUE_PIN_COMPAT     0U
#endif

#if defined(LED_ORANGE_GPIO_Port) && defined(LED_ORANGE_Pin)
#define BSP_LED_ORANGE_PORT_COMPAT  LED_ORANGE_GPIO_Port
#define BSP_LED_ORANGE_PIN_COMPAT   LED_ORANGE_Pin
#else
#define BSP_LED_ORANGE_PORT_COMPAT  NULL
#define BSP_LED_ORANGE_PIN_COMPAT   0U
#endif

#if defined(LED_WHITE_GPIO_Port) && defined(LED_WHITE_Pin)
#define BSP_LED_WHITE_PORT_COMPAT   LED_WHITE_GPIO_Port
#define BSP_LED_WHITE_PIN_COMPAT    LED_WHITE_Pin
#else
#define BSP_LED_WHITE_PORT_COMPAT   NULL
#define BSP_LED_WHITE_PIN_COMPAT    0U
#endif

static const BspGpioLed kGpioLeds[BSP_LED_DIGITAL_COUNT] = {
    [BSP_LED_GREEN]     = { BSP_LED_GREEN_PORT_COMPAT,   BSP_LED_GREEN_PIN_COMPAT,   &kLedConfig_Digital_ActiveHigh },
    [BSP_LED_YELLOW]    = { BSP_LED_YELLOW_PORT_COMPAT,  BSP_LED_YELLOW_PIN_COMPAT,  &kLedConfig_Digital_ActiveHigh },
    [BSP_LED_RED]       = { BSP_LED_RED_PORT_COMPAT,     BSP_LED_RED_PIN_COMPAT,     &kLedConfig_Digital_ActiveHigh },
    [BSP_LED_BLUE]      = { BSP_LED_BLUE_PORT_COMPAT,    BSP_LED_BLUE_PIN_COMPAT,    &kLedConfig_Digital_ActiveHigh },
    [BSP_LED_ORANGE]    = { BSP_LED_ORANGE_PORT_COMPAT,  BSP_LED_ORANGE_PIN_COMPAT,  &kLedConfig_Digital_ActiveHigh },
    [BSP_LED_WHITE]     = { BSP_LED_WHITE_PORT_COMPAT,   BSP_LED_WHITE_PIN_COMPAT,   &kLedConfig_Digital_ActiveHigh },
    [BSP_LED_BACKLIGHT] = { LCD_BL_CTRL_GPIO_Port, LCD_BL_CTRL_Pin, &kLedConfig_Backlight_PWM     },
};

static uint8_t BspLed_ClampPercent(uint8_t pct)
{
    return (pct > 100U) ? 100U : pct;
}

static RgbColor BspLed_ScaleRgbIntensity(RgbColor color, uint8_t intensity_pct)
{
    const uint32_t scale = (uint32_t)BspLed_ClampPercent(intensity_pct);
    RgbColor scaled = {
        .r = (uint8_t)(((uint32_t)color.r * scale + 50U) / 100U),
        .g = (uint8_t)(((uint32_t)color.g * scale + 50U) / 100U),
        .b = (uint8_t)(((uint32_t)color.b * scale + 50U) / 100U),
    };
    return scaled;
}

/* ===========================================================================
 *                          Hardware writebacks
 * =========================================================================*/

/* Status LED write: simple GPIO based on duty != 0 and polarity. */
static void BspLed_WriteGpio(const BspGpioLed* lh, uint8_t duty_pct)
{
    if (lh == NULL || lh->port == NULL || lh->config == NULL) {
        return;
    }

    GPIO_PinState s = (duty_pct != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET;
    if (lh->config->active_polarity == 0U) {
        s = (s == GPIO_PIN_SET) ? GPIO_PIN_RESET : GPIO_PIN_SET;
    }
    HAL_GPIO_WritePin(lh->port, lh->pin, s);
}

/* Backlight writeback: PB1 / TIM1_CH3N. */
static void BspLed_WriteBacklightHw(uint8_t duty_pct)
{
    uint32_t period = __HAL_TIM_GET_AUTORELOAD(&htim1);
    uint32_t compare = ((uint32_t)duty_pct * (period + 1U)) / 100U;
    if (compare > (period + 1U)) {
        compare = period + 1U;
    }
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, compare);
}

/* RGB channel writebacks: LPTIM compare register.
 * Physical wiring (verified against the board):
 *   PA4 / LPTIM2_CH1 -> PW_LEDR
 *   PB0 / LPTIM3_CH1 -> PW_LEDG
 *   PA7 / LPTIM2_CH2 -> PW_LEDB
 */
static void BspLed_WriteRgbChannel(LedChannelIndex ch,
                                   const LedConfig* config,
                                   uint8_t duty_pct)
{
    uint8_t effective_duty_pct = duty_pct;

    if (config != NULL && config->active_polarity == 0U) {
        effective_duty_pct = (uint8_t)(100U - duty_pct);
    }

    uint32_t compare = ((uint32_t)effective_duty_pct * BSP_LED_LPTIM_PERIOD) / 100U;
    switch (ch) {
        case LED_CH_R:
            __HAL_LPTIM_COMPARE_SET(&hlptim2, LPTIM_CHANNEL_1, compare);
            break;
        case LED_CH_G:
            __HAL_LPTIM_COMPARE_SET(&hlptim3, LPTIM_CHANNEL_1, compare);
            break;
        case LED_CH_B:
            __HAL_LPTIM_COMPARE_SET(&hlptim2, LPTIM_CHANNEL_2, compare);
            break;
        default: break;
    }
}

/* ===========================================================================
 *                              Lifecycle
 * =========================================================================*/

void BspLed_Init(void)
{
    /* Reset all driver state to a known baseline. */
    for (uint32_t i = 0U; i < (uint32_t)BSP_LED_DIGITAL_COUNT; ++i) {
        (void)led_reset(&s_led_state[i]);
    }
    (void)rgb_led_reset(&s_rgb_state);

    /* Status LEDs default OFF. */
    for (uint32_t i = 0U; i < (uint32_t)BSP_LED_BACKLIGHT; ++i) {
        BspLed_WriteGpio(&kGpioLeds[i], 0U);
    }

    /* Backlight default 100% (display visible at boot). */
    s_led_state[BSP_LED_BACKLIGHT].brightness_pct = 100U;
    s_led_state[BSP_LED_BACKLIGHT].mode           = LED_MODE_ON;
    s_led_state[BSP_LED_BACKLIGHT].output_level   = 100U;
    BspLed_WriteBacklightHw(100U);
    (void)HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_3);

    /* Start LPTIM PWM channels for the RGB power LED. */
    (void)HAL_LPTIM_PWM_Start(&hlptim2, LPTIM_CHANNEL_1);   /* PA4  - B */
    (void)HAL_LPTIM_PWM_Start(&hlptim2, LPTIM_CHANNEL_2);   /* PA7  - G */
    (void)HAL_LPTIM_PWM_Start(&hlptim3, LPTIM_CHANNEL_1);   /* PB0  - R */

    /* RGB at solid black. */
    BspLed_WriteRgbChannel(LED_CH_R, &kRgbLedConfig_PowerLed.ch[LED_CH_R], 0U);
    BspLed_WriteRgbChannel(LED_CH_G, &kRgbLedConfig_PowerLed.ch[LED_CH_G], 0U);
    BspLed_WriteRgbChannel(LED_CH_B, &kRgbLedConfig_PowerLed.ch[LED_CH_B], 0U);
}

void BspLed_Tick(uint32_t now_ms)
{
    /* Single-channel LEDs (status + backlight). */
    for (uint32_t i = 0U; i < (uint32_t)BSP_LED_DIGITAL_COUNT; ++i) {
        const BspGpioLed* lh = &kGpioLeds[i];
        (void)led_update(&s_led_state[i], lh->config, now_ms);
        if ((BspLedId)i == BSP_LED_BACKLIGHT) {
            BspLed_WriteBacklightHw(s_led_state[i].output_level);
        } else {
            BspLed_WriteGpio(lh, s_led_state[i].output_level);
        }
    }

    /* RGB power LED. */
    (void)rgb_led_update(&s_rgb_state, &kRgbLedConfig_PowerLed, now_ms);
    BspLed_WriteRgbChannel(LED_CH_R, &kRgbLedConfig_PowerLed.ch[LED_CH_R],
                           s_rgb_state.ch[LED_CH_R].output_level);
    BspLed_WriteRgbChannel(LED_CH_G, &kRgbLedConfig_PowerLed.ch[LED_CH_G],
                           s_rgb_state.ch[LED_CH_G].output_level);
    BspLed_WriteRgbChannel(LED_CH_B, &kRgbLedConfig_PowerLed.ch[LED_CH_B],
                           s_rgb_state.ch[LED_CH_B].output_level);
}

/* ===========================================================================
 *                        Single-channel setter wrappers
 * =========================================================================*/

static LedState* BspLed_StateOf(BspLedId id)
{
    if ((uint32_t)id >= (uint32_t)BSP_LED_DIGITAL_COUNT) return NULL;
    return &s_led_state[id];
}

LedStatus BspLed_On(BspLedId id, uint8_t brightness_pct, uint32_t transition_ms)
{
    LedState* s = BspLed_StateOf(id);
    if (s == NULL) return LED_ERR_INVALID_PARAM;
    return led_set_on(s, brightness_pct, transition_ms);
}

LedStatus BspLed_Off(BspLedId id, uint32_t transition_ms)
{
    LedState* s = BspLed_StateOf(id);
    if (s == NULL) return LED_ERR_INVALID_PARAM;
    return led_set_off(s, transition_ms);
}

LedStatus BspLed_SetBacklight(uint8_t brightness_pct, uint32_t transition_ms)
{
    if (brightness_pct == 0U) {
        return led_set_off(&s_led_state[BSP_LED_BACKLIGHT], transition_ms);
    }
    return led_set_on(&s_led_state[BSP_LED_BACKLIGHT], brightness_pct, transition_ms);
}

/* ===========================================================================
 *                            RGB setter wrappers
 * =========================================================================*/

LedStatus BspRgb_SetColor(RgbColor color, uint8_t intensity_pct, uint32_t transition_ms)
{
    return rgb_led_set_color(&s_rgb_state,
                             BspLed_ScaleRgbIntensity(color, intensity_pct),
                             transition_ms);
}

LedStatus BspRgb_SetColorHex(uint32_t hex_color, uint8_t intensity_pct, uint32_t transition_ms)
{
    return BspRgb_SetColor(RGB_FROM_HEX(hex_color), intensity_pct, transition_ms);
}

LedStatus BspRgb_Crossfade(RgbColor color_a, RgbColor color_b,
                           uint8_t intensity_pct,
                           uint32_t duration_ms, int32_t repeat_count,
                           uint32_t transition_ms)
{
    return rgb_led_set_crossfade(&s_rgb_state,
                                 BspLed_ScaleRgbIntensity(color_a, intensity_pct),
                                 BspLed_ScaleRgbIntensity(color_b, intensity_pct),
                                 duration_ms, repeat_count, transition_ms);
}
