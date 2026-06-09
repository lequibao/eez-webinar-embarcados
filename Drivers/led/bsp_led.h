/**
  ******************************************************************************
  * @file    bsp_led.h
  * @brief   Board-level LED inventory for the STM32U5G9J-DK2 demo board.
  *          Wraps led_driver.h with concrete LED IDs and HAL wiring.
  *
  *          Inventory (from STM32U5G9J-DK2.ioc):
  *
  *          Status LEDs (digital GPIO, active-high, push-pull):
  *            BSP_LED_GREEN   PE2
  *            BSP_LED_YELLOW  PC13
  *            BSP_LED_RED     PF2
  *            BSP_LED_BLUE    PB4
  *            BSP_LED_ORANGE  PB5
  *            BSP_LED_WHITE   PG15
  *
 *          Power-button RGB LED (common-anode RGB, low-side NMOS sinks
 *          driven from LPTIM PWM):
 *            R = PB0 (LPTIM3_CH1)
 *            G = PA7 (LPTIM2_CH2)
 *            B = PA4 (LPTIM2_CH1)
  *
 *          Display backlight (PWM, 0..100%):
 *            LCD_BL_CTRL = PB1 (TIM1_CH3N)
  ******************************************************************************
  */
#ifndef BSP_LED_H
#define BSP_LED_H

#include <stdint.h>
#include "led_driver.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BSP_LED_GREEN = 0,
    BSP_LED_YELLOW,
    BSP_LED_RED,
    BSP_LED_BLUE,
    BSP_LED_ORANGE,
    BSP_LED_WHITE,
    BSP_LED_BACKLIGHT,
    BSP_LED_DIGITAL_COUNT,    /* sentinel — count of single-channel LEDs */
} BspLedId;

/* ----- Lifecycle --------------------------------------------------------- */

/**
 * @brief Initialise all LEDs and start the LPTIM PWM channels for the RGB.
 *        Must be called after MX_GPIO_Init / MX_TIM1_Init /
 *        MX_LPTIM2_Init / MX_LPTIM3_Init.
 *        Leaves all status LEDs OFF and RGB at solid black.
 *        Backlight is left at 100% (matching the boot default in gpio.c).
 */
void BspLed_Init(void);

/**
 * @brief Tick the LED engine. Call from a single task (not an ISR) at a
 *        regular cadence (recommended 10..30 ms). Computes new duty cycles
 *        for all LEDs and writes them to hardware.
 *
 * @param now_ms  Free-running millisecond timestamp (e.g. HAL_GetTick(),
 *                osKernelGetTickCount() / configTICK_RATE_HZ-equivalent).
 */
void BspLed_Tick(uint32_t now_ms);

/* ----- Single-channel setters (status LEDs + backlight) ------------------ */
/* All setters return LED_OK on success or an LedStatus error code. */

LedStatus BspLed_On(BspLedId id, uint8_t brightness_pct, uint32_t transition_ms);
LedStatus BspLed_Off(BspLedId id, uint32_t transition_ms);

/* ----- Backlight convenience -------------------------------------------- */

/**
 * @brief Set the display backlight to a fixed brightness, 0..100%.
 *        Equivalent to BspLed_On(BSP_LED_BACKLIGHT, pct, transition_ms),
 *        with the special case that 0% maps to BspLed_Off().
 */
LedStatus BspLed_SetBacklight(uint8_t brightness_pct, uint32_t transition_ms);

/* ----- RGB power LED ---------------------------------------------------- */

LedStatus BspRgb_SetColor(RgbColor color, uint8_t intensity_pct, uint32_t transition_ms);
LedStatus BspRgb_SetColorHex(uint32_t hex_color, uint8_t intensity_pct, uint32_t transition_ms);
LedStatus BspRgb_Crossfade(RgbColor color_a, RgbColor color_b,
                           uint8_t intensity_pct,
                           uint32_t duration_ms, int32_t repeat_count,
                           uint32_t transition_ms);

#ifdef __cplusplus
}
#endif
#endif /* BSP_LED_H */
