/**
  ******************************************************************************
  * @file    svc_led.h
  * @brief   FreeRTOS LED service — periodic ticker for the BSP/driver layer.
  *
  *          The service is intentionally minimal: it owns the task that calls
  *          BspLed_Tick(now_ms) at a fixed cadence so the led_driver engine
  *          can advance time-based modes (blink, pulse, crossfade, transitions).
  *
  *          All LED commands flow through the BSP API in bsp_led.h directly —
  *          there is no queue, no command façade. Setters are just pointer +
  *          arithmetic on caller-owned state and may be invoked from any task.
  *
  *          Layering:
  *              caller / arbitration → BspLed_*    (mutates LedState)
  *                                          ↑
  *                              svc_led task → BspLed_Tick (runs the engine
  *                                                          and writes HW)
  ******************************************************************************
  */
#ifndef SVC_LED_H
#define SVC_LED_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialise the BSP and start the LED ticker task.
 *        Call once from MX_FREERTOS_Init() after MX_LPTIM*_Init has run.
 */
void SvcLed_Start(void);

#ifdef __cplusplus
}
#endif
#endif /* SVC_LED_H */
