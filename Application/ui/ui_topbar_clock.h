/**
 * @file  ui_topbar_clock.h
 * @brief Drives the top-bar clock label (objects.lbtoptext) on commonscreen.
 *
 * Reads the wall clock once per second and renders it as "DD/MM/YYYY HH:MM:SS".
 *   - Firmware build  : Time_GetDateTime() pulls from the RTC.
 *   - Simulator build : starts from Time_GetDateTime() (the static in
 *                       ui_hw_compat.h) and increments locally every second.
 *
 * Safe to call when lbtoptext does not exist yet — the call no-ops.
 */
#ifndef APPLICATION_UI_UI_TOPBAR_CLOCK_H
#define APPLICATION_UI_UI_TOPBAR_CLOCK_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Create the persistent layer_top clock label. Must be called after
 * ui_init() so lv_layer_top() returns a valid object. */
void UiTopbarClock_Init(void);

/* Update the label text. Safe to call at the lvgl loop cadence; internal
 * 1-second throttle. */
void UiTopbarClock_Tick(void);

/* Recolour the label when the theme flips. */
void UiTopbarClock_OnThemeChange(bool dark);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_UI_UI_TOPBAR_CLOCK_H */
