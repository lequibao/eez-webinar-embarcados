/**
 * @file  app_process.h
 * @brief Process state machine + sensor polling + RGB-by-state driver.
 *
 * Single place where the demo's "business logic" lives. Owns the transitions
 * between PROCESS_STOPPED/STARTING/RUNNING/WARNING/ALARM, evaluates temperature
 * limits, drains the SvcTemperatureMonitor queue, and commands the power LED to
 * the colour mandated by the process-state → RGB table in app_process.c.
 *
 * Threading: every function in this header is intended to run on lvglTask,
 * either via UI event callbacks (action_btn_*) or from the per-frame
 * AppProcess_Tick() invocation in app_freertos.c.
 */
#ifndef APPLICATION_UI_APP_PROCESS_H
#define APPLICATION_UI_APP_PROCESS_H

#include <stdbool.h>
#include <stdint.h>

#include "app_context.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Setpoint step granularity, in x10 units (i.e. 1 = 0.1 of the unit).
 * The simulator uses a whole-unit step so every press visibly changes the
 * integer the home screen renders (the labels show whole numbers, so a 0.5
 * step would only move the display every other press). */
#ifdef EEZ_LVGL_SIMULATOR
#define APP_PROCESS_TEMPERATURE_STEP_X10 10 /* 1.0 unit per press (simulator) */
#else
#define APP_PROCESS_TEMPERATURE_STEP_X10 5  /* 0.5 C per press (hardware) */
#endif

void AppProcess_Init(void);
void AppProcess_Tick(void);

/* Event entry points — called from actions.c on user input. */
void AppProcess_Start(void);
void AppProcess_Stop(void);

bool AppProcess_IncTemperatureSetpoint(void);
bool AppProcess_DecTemperatureSetpoint(void);

void AppProcess_SelectMode(app_op_mode_t mode);

void AppProcess_SimulateSensorError(void);
void AppProcess_ClearSensorError(void);

/* Direct RGB override (used by the manual RGB demo, when the EEZ-side
 * screen is added later). Stays effective until the next process state
 * transition reasserts the state-based colour. */
void AppProcess_SetRgbOverride(uint8_t r, uint8_t g, uint8_t b);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_UI_APP_PROCESS_H */
