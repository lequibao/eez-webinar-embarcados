/**
 * @file  app_context.h
 * @brief Central runtime state for the LVGL + EEZ Studio demo.
 *
 * One source of truth for everything the UI reflects: process state machine,
 * temperature setpoint, sensor status, selected mode, language, theme,
 * RGB target, analog I/O state. Lives entirely in `Application/ui/`, has no
 * hardware dependencies — services and drivers are touched from
 * app_process.c, never from here.
 *
 * Accessor pattern: all reads and writes go through the inline-or-defined
 * Get/Set functions. The struct fields are not exposed directly. Every
 * mutator that touches `process_state` should go through AppProcess_*
 * (app_process.h), which keeps state-transition side-effects (RGB color,
 * alarm log entries) consistent.
 *
 * All read/write traffic happens on `lvglTask`. Cross-task data delivery is
 * handled by the SvcTemperatureMonitor queue (drained from lvglTask), so no
 * explicit mutex is needed here. If a future writer runs on another task,
 * add a CMSIS-RTOS mutex around AppContext_Snapshot and the multi-field
 * setters.
 */
#ifndef APPLICATION_UI_APP_CONTEXT_H
#define APPLICATION_UI_APP_CONTEXT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Process state machine.
 * STARTING is a transient state used during the Stop→Run transition;
 * PAUSED is reserved for future use. */
typedef enum {
    PROCESS_STOPPED  = 0,
    PROCESS_STARTING = 1,
    PROCESS_RUNNING  = 2,
    PROCESS_PAUSED   = 3,
    PROCESS_WARNING  = 4,
    PROCESS_ALARM    = 5,
    PROCESS_STATE_COUNT
} process_state_t;

typedef enum {
    SENSOR_OK = 0,
    SENSOR_DISCONNECTED,
    SENSOR_OUT_OF_RANGE,
    SENSOR_ERROR
} sensor_status_t;

typedef enum {
    OP_MODE_MANUAL = 0,
    OP_MODE_AUTOMATIC,
    OP_MODE_HARDWARE_TEST,
    OP_MODE_CALIBRATION,
    OP_MODE_DEMONSTRATION,
    OP_MODE_SERVICE,
    OP_MODE_COUNT
} app_op_mode_t;

/* All numeric process values are stored in tenths-of-a-unit ("x10") so they
 * round-trip cleanly through the existing vars.c text buffers without
 * pulling in floating-point. */
typedef struct {
    /* Temperature */
    int32_t  temperature_value_x10;       /* current measured temperature */
    int32_t  temperature_setpoint_x10;
    int32_t  temperature_min_x10;         /* setpoint clamp */
    int32_t  temperature_max_x10;
    int32_t  temperature_warning_x10;     /* value above this → WARNING state */
    int32_t  temperature_alarm_x10;       /* value above this → ALARM state */

    /* State machine + sensor */
    process_state_t process_state;
    sensor_status_t sensor_status;
    bool            sensor_error_simulated;

    /* User selections */
    app_op_mode_t  selected_mode;
    uint8_t        selected_language; /* ui_language_t */

    /* RGB LED target — what colour we last commanded the power LED to */
    uint8_t rgb_target_r;
    uint8_t rgb_target_g;
    uint8_t rgb_target_b;
} app_context_t;

/* ------------------------------------------------------------------------- */
/* Lifecycle                                                                  */
/* ------------------------------------------------------------------------- */

void AppContext_Init(void);

/* Copy the entire struct out. Useful for AppUi_PushToWidgets which wants a
 * coherent snapshot. */
void AppContext_Snapshot(app_context_t *out);

/* ------------------------------------------------------------------------- */
/* Read accessors                                                             */
/* ------------------------------------------------------------------------- */

process_state_t AppContext_GetProcessState(void);
bool            AppContext_GetSensorErrorSimulated(void);
app_op_mode_t   AppContext_GetOpMode(void);

int32_t AppContext_GetTemperatureValue_x10(void);
int32_t AppContext_GetTemperatureSetpoint_x10(void);
int32_t AppContext_GetTemperatureMin_x10(void);
int32_t AppContext_GetTemperatureMax_x10(void);
int32_t AppContext_GetTemperatureWarning_x10(void);
int32_t AppContext_GetTemperatureAlarm_x10(void);

/* ------------------------------------------------------------------------- */
/* Write accessors                                                            */
/* ------------------------------------------------------------------------- */

/* Direct setters — do NOT call SetProcessState from UI code; go through
 * AppProcess_Start/Stop which keeps RGB and alarm log in sync. */
void AppContext_SetProcessState(process_state_t state);
void AppContext_SetSensorStatus(sensor_status_t status);
void AppContext_SetSensorErrorSimulated(bool simulated);
void AppContext_SetOpMode(app_op_mode_t mode);
void AppContext_SetLanguage(uint8_t lang);

void AppContext_SetTemperatureValue_x10(int32_t v);
void AppContext_SetTemperatureSetpoint_x10(int32_t v);

void AppContext_SetRgbTarget(uint8_t r, uint8_t g, uint8_t b);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_UI_APP_CONTEXT_H */
