/**
 * @file  app_context.c
 * @brief Storage and accessors for app_context_t.
 *
 * The context lives as a static instance with `volatile` qualifier on the
 * scalar fields that are read from one task and written from another. In
 * the current design everything runs on lvglTask, so `volatile` is mostly
 * future-proofing — it does not replace a mutex for multi-field consistency,
 * which is why AppContext_Snapshot copies the whole struct under
 * interrupts-enabled scheduler-coherent conditions (single-task today, mutex
 * later if needed).
 */
#include "app_context.h"

#include <string.h>

/* Defaults chosen for the PT1000 temperature demo:
 *   temperature 0..60 C (4-char text buffer, integer display),
 *   setpoint starts at 25.0 C,
 *   warning at 45.0 C, alarm at 55.0 C. */
#define APP_DEFAULT_TEMPERATURE_MIN_X10        0
#define APP_DEFAULT_TEMPERATURE_MAX_X10        600
#define APP_DEFAULT_TEMPERATURE_SETPOINT_X10   250
#define APP_DEFAULT_TEMPERATURE_WARNING_X10    450
#define APP_DEFAULT_TEMPERATURE_ALARM_X10      550

static app_context_t s_ctx;

void AppContext_Init(void) {
    memset(&s_ctx, 0, sizeof(s_ctx));

    s_ctx.temperature_min_x10      = APP_DEFAULT_TEMPERATURE_MIN_X10;
    s_ctx.temperature_max_x10      = APP_DEFAULT_TEMPERATURE_MAX_X10;
    s_ctx.temperature_setpoint_x10 = APP_DEFAULT_TEMPERATURE_SETPOINT_X10;
    s_ctx.temperature_warning_x10  = APP_DEFAULT_TEMPERATURE_WARNING_X10;
    s_ctx.temperature_alarm_x10    = APP_DEFAULT_TEMPERATURE_ALARM_X10;

    s_ctx.process_state         = PROCESS_STOPPED;
    s_ctx.sensor_status         = SENSOR_OK;
    s_ctx.selected_mode         = OP_MODE_MANUAL;
    s_ctx.selected_language     = 0; /* English */

    /* PROCESS_STOPPED → blue */
    s_ctx.rgb_target_r = 0;
    s_ctx.rgb_target_g = 0;
    s_ctx.rgb_target_b = 0xFF;
}

void AppContext_Snapshot(app_context_t *out) {
    if (out == NULL) {
        return;
    }
    *out = s_ctx;
}

/* ------------------------------------------------------------------------- */
/* Read accessors                                                             */
/* ------------------------------------------------------------------------- */

process_state_t AppContext_GetProcessState(void)         { return s_ctx.process_state; }
bool            AppContext_GetSensorErrorSimulated(void) { return s_ctx.sensor_error_simulated; }
app_op_mode_t   AppContext_GetOpMode(void)               { return s_ctx.selected_mode; }

int32_t AppContext_GetTemperatureValue_x10(void)    { return s_ctx.temperature_value_x10; }
int32_t AppContext_GetTemperatureSetpoint_x10(void) { return s_ctx.temperature_setpoint_x10; }
int32_t AppContext_GetTemperatureMin_x10(void)      { return s_ctx.temperature_min_x10; }
int32_t AppContext_GetTemperatureMax_x10(void)      { return s_ctx.temperature_max_x10; }
int32_t AppContext_GetTemperatureWarning_x10(void)  { return s_ctx.temperature_warning_x10; }
int32_t AppContext_GetTemperatureAlarm_x10(void)    { return s_ctx.temperature_alarm_x10; }

/* ------------------------------------------------------------------------- */
/* Write accessors                                                            */
/* ------------------------------------------------------------------------- */

void AppContext_SetProcessState(process_state_t state) {
    if ((unsigned)state < (unsigned)PROCESS_STATE_COUNT) {
        s_ctx.process_state = state;
    }
}

void AppContext_SetSensorStatus(sensor_status_t status)  { s_ctx.sensor_status = status; }
void AppContext_SetSensorErrorSimulated(bool simulated)  { s_ctx.sensor_error_simulated = simulated; }
void AppContext_SetOpMode(app_op_mode_t mode) {
    if ((unsigned)mode < (unsigned)OP_MODE_COUNT) {
        s_ctx.selected_mode = mode;
    }
}
void AppContext_SetLanguage(uint8_t lang)                { s_ctx.selected_language = lang; }

void AppContext_SetTemperatureValue_x10(int32_t v)          { s_ctx.temperature_value_x10 = v; }

void AppContext_SetTemperatureSetpoint_x10(int32_t v) {
    if (v < s_ctx.temperature_min_x10) v = s_ctx.temperature_min_x10;
    if (v > s_ctx.temperature_max_x10) v = s_ctx.temperature_max_x10;
    s_ctx.temperature_setpoint_x10 = v;
}

void AppContext_SetRgbTarget(uint8_t r, uint8_t g, uint8_t b) {
    s_ctx.rgb_target_r = r;
    s_ctx.rgb_target_g = g;
    s_ctx.rgb_target_b = b;
}
