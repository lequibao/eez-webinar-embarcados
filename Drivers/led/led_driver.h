/**
  ******************************************************************************
  * @file    led_driver.h
  * @brief   Hardware-agnostic LED control engine (single-channel + RGB).
  *          Caller-owned state, no dynamic memory, no HAL/CMSIS dependency.
  *          Spec: .claude/implementations/led_driver.md
  ******************************************************************************
  *
  * Usage model:
  *   1. Caller defines a `LedConfig` (ROM) and a `LedState` (RAM) per LED.
  *   2. Caller invokes mode setters (led_set_on, led_set_blink, ...) at any
  *      time. Setters only mutate state; they never touch hardware.
  *   3. Caller calls led_update(state, config, now_ms) at a regular cadence
  *      (typically 10-50 ms) and reads state->output_level (0..100).
  *   4. Caller writes that level to GPIO / PWM / LPTIM compare register.
  *
  * Timestamps are uint32_t milliseconds. Rollover (~49.7 days) is handled by
  * unsigned subtraction; valid as long as updates happen more often than that.
  *
  ******************************************************************************
  */
#ifndef LED_DRIVER_H
#define LED_DRIVER_H

#include <stdint.h>
#include <stddef.h>     /* NULL for inline use by callers */

#ifdef __cplusplus
extern "C" {
#endif

/* ===========================================================================
 *                          Status / return codes
 * =========================================================================*/
typedef enum {
    LED_OK = 0,
    LED_ERR_NULL_PTR,
    LED_ERR_INVALID_CONFIG,
    LED_ERR_INVALID_PARAM,
    LED_ERR_UNSUPPORTED,    /* feature not available for this output_type */
} LedStatus;

/* ===========================================================================
 *                           Single-channel types
 * =========================================================================*/

typedef enum {
    LED_OUTPUT_DIGITAL = 0, /* GPIO; output_level always 0 or 100 */
    LED_OUTPUT_PWM     = 1, /* PWM; output_level 0..100 with full fade support */
} LedOutputType;

typedef enum {
    LED_MODE_OFF = 0,
    LED_MODE_ON,
    LED_MODE_BLINK,
    LED_MODE_PULSE,         /* PWM only */
    LED_MODE_ONESHOT,
    LED_MODE_PATTERN,
    LED_MODE_TRANSITION,    /* internal: linear ramp into pending_mode */
} LedMode;

typedef struct {
    uint8_t  level_pct;     /* PWM: 0..100. Digital: 0=off, >0=on. */
    uint16_t duration_ms;   /* hold time before advancing */
} LedPatternStep;

typedef struct {
    LedOutputType output_type;
    uint8_t       active_polarity;     /* 1 = active-high, 0 = active-low */
    uint8_t       max_brightness_pct;  /* PWM ceiling, 0..100 */
    uint16_t      update_interval_ms;  /* informational; for caller tick design */
} LedConfig;

/* Per-mode parameter cache. Union keeps LedState compact. */
typedef union {
    struct {
        uint32_t on_ms;
        uint32_t off_ms;
    } blink;
    struct {
        uint32_t rise_ms;
        uint32_t hold_ms;
        uint32_t fall_ms;
    } pulse;
    struct {
        uint32_t duration_ms;
    } oneshot;
    struct {
        const LedPatternStep* steps;
        uint8_t  step_count;
        uint8_t  step_index;
        uint32_t step_start_ms;
    } pattern;
} LedParams;

typedef struct {
    LedMode  mode;                     /* current mode (incl. TRANSITION) */
    LedMode  pending_mode;              /* mode to enter when TRANSITION ends */
    uint8_t  output_level;              /* last computed duty 0..100 */
    uint8_t  brightness_pct;            /* active brightness setting */
    uint8_t  transition_start_level;    /* output_level snapshot at trs entry */
    uint8_t  transition_target_level;   /* output_level at trs hand-off */
    uint8_t  _pad0;
    uint8_t  _pad1;
    uint32_t mode_start_ms;             /* timestamp current mode entered */
    uint32_t transition_start_ms;
    uint32_t transition_duration_ms;
    int32_t  repeat_count;              /* -1 = infinite, 0 = once, N = N reps */
    LedParams params;
    LedParams pending_params;           /* cached for hand-off after TRANSITION */
} LedState;

/* ===========================================================================
 *                           Single-channel API
 * =========================================================================*/

/**
 * @brief Reset a state object to a fully off, zero-initialised baseline.
 *        Equivalent to memset(state, 0, sizeof(*state)). Always immediate.
 */
LedStatus led_reset(LedState* state);

/**
 * @brief Recompute output_level for the current timestamp. Call at a fixed
 *        cadence (recommended 10-50 ms) or every event-loop iteration.
 *        Non-blocking, ISR-safe. After the call, read state->output_level.
 */
LedStatus led_update(LedState* state,
                     const LedConfig* config,
                     uint32_t timestamp_ms);

/* Mode setters. transition_ms = 0 → instant; > 0 → linear ramp from current
   output_level to the new mode's entry level over transition_ms milliseconds.
   On DIGITAL configs, transition_ms is silently clamped to 0 for supported
   modes; PULSE and standalone BRIGHTNESS return LED_ERR_UNSUPPORTED. */

LedStatus led_set_on(LedState* state,
                     uint8_t brightness_pct,
                     uint32_t transition_ms);

LedStatus led_set_off(LedState* state,
                      uint32_t transition_ms);

LedStatus led_set_brightness(LedState* state,
                             uint8_t brightness_pct,
                             uint32_t transition_ms);

LedStatus led_set_blink(LedState* state,
                        uint8_t  brightness_pct,
                        uint32_t on_ms,
                        uint32_t off_ms,
                        int32_t  repeat_count,
                        uint32_t transition_ms);

LedStatus led_set_pulse(LedState* state,
                        uint8_t  brightness_pct,
                        uint32_t rise_ms,
                        uint32_t hold_ms,
                        uint32_t fall_ms,
                        int32_t  repeat_count,
                        uint32_t transition_ms);

LedStatus led_set_oneshot(LedState* state,
                          uint8_t  brightness_pct,
                          uint32_t duration_ms,
                          uint32_t transition_ms);

/* ===========================================================================
 *                              RGB types
 * =========================================================================*/

typedef enum {
    LED_CH_R = 0,
    LED_CH_G = 1,
    LED_CH_B = 2,
    LED_CH_COUNT = 3,
} LedChannelIndex;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} RgbColor;

#define RGB_FROM_HEX(hex)                                          \
    ((RgbColor){ .r = (uint8_t)(((uint32_t)(hex) >> 16) & 0xFFU),  \
                 .g = (uint8_t)(((uint32_t)(hex) >>  8) & 0xFFU),  \
                 .b = (uint8_t)(((uint32_t)(hex)      ) & 0xFFU) })

/* Predefined colors (compile-time constants). */
#define RGB_OFF     RGB_FROM_HEX(0x000000)
#define RGB_RED     RGB_FROM_HEX(0xFF0000)
#define RGB_GREEN   RGB_FROM_HEX(0x00FF00)
#define RGB_BLUE    RGB_FROM_HEX(0x0000FF)
#define RGB_YELLOW  RGB_FROM_HEX(0xFFFF00)
#define RGB_ORANGE  RGB_FROM_HEX(0xFF8C00)
#define RGB_CYAN    RGB_FROM_HEX(0x00FFFF)
#define RGB_MAGENTA RGB_FROM_HEX(0xFF00FF)
#define RGB_WHITE   RGB_FROM_HEX(0xFFFFFF)

typedef enum {
    RGB_MODE_OFF = 0,
    RGB_MODE_SOLID,
    RGB_MODE_BLINK,
    RGB_MODE_PULSE,
    RGB_MODE_CROSSFADE,
} RgbMode;

typedef struct {
    LedConfig ch[LED_CH_COUNT];   /* [0]=R, [1]=G, [2]=B */
} RgbLedConfig;

typedef struct {
    LedState ch[LED_CH_COUNT];    /* per-channel engine state */
    RgbMode  rgb_mode;
    uint8_t  crossfade_dir;       /* 0 = A→B, 1 = B→A */
    uint8_t  _pad0;
    uint8_t  _pad1;
    RgbColor target_color;        /* SOLID/BLINK/PULSE target */
    RgbColor start_color;         /* CROSSFADE colour A */
    RgbColor end_color;           /* CROSSFADE colour B */
    uint32_t mode_start_ms;
    int32_t  repeat_count;
    uint32_t param_duration_ms;   /* CROSSFADE half-cycle duration */
    uint32_t transition_ms;       /* per-channel pre-roll into rgb_mode */
} RgbLedState;

/* ===========================================================================
 *                              RGB API
 * =========================================================================*/

LedStatus rgb_led_reset(RgbLedState* state);

LedStatus rgb_led_update(RgbLedState* state,
                         const RgbLedConfig* config,
                         uint32_t timestamp_ms);

LedStatus rgb_led_set_color(RgbLedState* state,
                            RgbColor color,
                            uint32_t transition_ms);

LedStatus rgb_led_set_color_hex(RgbLedState* state,
                                uint32_t hex_color,
                                uint32_t transition_ms);

LedStatus rgb_led_set_crossfade(RgbLedState* state,
                                RgbColor color_a,
                                RgbColor color_b,
                                uint32_t duration_ms,
                                int32_t  repeat_count,
                                uint32_t transition_ms);

#ifdef __cplusplus
}
#endif
#endif /* LED_DRIVER_H */
