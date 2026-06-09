/**
 * @file  app_process.c
 * @brief State machine, sensor polling, and RGB-by-state driver.
 *
 * Hardware coupling is confined to AppProcess_Tick (which drains the
 * temperature queue and writes to the RGB LED) and AppProcess_DriveRgb. Both
 * paths gate on EEZ_LVGL_SIMULATOR so the simulator build compiles cleanly
 * without HAL/FreeRTOS.
 *
 * Temperature input: the PT1000 readings from SvcTemperatureMonitor are used
 * directly as the process value. On the simulator, we generate a deterministic
 * ramp around the current temperature setpoint.
 */
#include "app_process.h"

#include "app_alarm_log.h"
#include "app_audio_feedback.h"
#include "app_context.h"

#include <stdbool.h>
#include <stdint.h>

#ifndef EEZ_LVGL_SIMULATOR
#include "cmsis_os2.h"
#include "bsp_led.h"
#include "svc_power_state.h"
#include "svc_temperature_monitor.h"
#else
#include "lvgl/lvgl.h"
#endif

/* ------------------------------------------------------------------------- */
/* State → RGB colour table                                                  */
/* ------------------------------------------------------------------------- */

static const uint32_t k_state_color_hex[PROCESS_STATE_COUNT] = {
    [PROCESS_STOPPED]  = 0x0000FFu, /* Blue   */
    [PROCESS_STARTING] = 0x00FFFFu, /* Cyan   */
    [PROCESS_RUNNING]  = 0x00FF00u, /* Green  */
    [PROCESS_PAUSED]   = 0xFFFFFFu, /* White  */
    [PROCESS_WARNING]  = 0xFFFF00u, /* Yellow */
    [PROCESS_ALARM]    = 0xFF0000u, /* Red    */
};

#define APP_PROCESS_SERVICE_RGB_HEX        0x800080u  /* Purple */
#define APP_PROCESS_DEFAULT_INTENSITY_PCT  60u

/* Latched manual override — cleared by next FSM-driven RGB update. */
static bool     s_rgb_override_active;
static uint8_t  s_rgb_override_r;
static uint8_t  s_rgb_override_g;
static uint8_t  s_rgb_override_b;

/* ------------------------------------------------------------------------- */
/* Helpers                                                                    */
/* ------------------------------------------------------------------------- */

static void drive_rgb_from_hex(uint32_t hex) {
    uint8_t r = (uint8_t)((hex >> 16) & 0xFFu);
    uint8_t g = (uint8_t)((hex >>  8) & 0xFFu);
    uint8_t b = (uint8_t)( hex        & 0xFFu);
    AppContext_SetRgbTarget(r, g, b);

#ifndef EEZ_LVGL_SIMULATOR
    /* During boot and shutdown the power-state service owns the RGB to
     * present the breathing animation — only drive when we're in steady ON. */
    if (SvcPowerState_GetMode() == SVC_POWER_STATE_ON) {
        (void)BspRgb_SetColorHex(hex, APP_PROCESS_DEFAULT_INTENSITY_PCT, 0U);
    }
#endif
}

static void apply_rgb_for_state(process_state_t state) {
    if (s_rgb_override_active) {
        return; /* manual override has the floor */
    }

    uint32_t hex;
    if (AppContext_GetOpMode() == OP_MODE_SERVICE) {
        hex = APP_PROCESS_SERVICE_RGB_HEX;
    } else if ((unsigned)state < (unsigned)PROCESS_STATE_COUNT) {
        hex = k_state_color_hex[state];
    } else {
        hex = 0u;
    }
    drive_rgb_from_hex(hex);
}

static void transition_to(process_state_t new_state) {
    process_state_t cur = AppContext_GetProcessState();
    if (cur == new_state) {
        return;
    }
    AppContext_SetProcessState(new_state);
    apply_rgb_for_state(new_state);
}

/* ------------------------------------------------------------------------- */
/* Sensor input                                                               */
/* ------------------------------------------------------------------------- */

#ifndef EEZ_LVGL_SIMULATOR
static void drain_temperature_queue(void) {
    osMessageQueueId_t q = SvcTemperatureMonitor_GetQueue();
    if (q == NULL) {
        return;
    }

    SvcTemperature_Reading_t r;
    /* Drain everything available so we always work from the freshest sample. */
    while (osMessageQueueGet(q, &r, NULL, 0U) == osOK) {
        int32_t mdeg = r.temperature_mdegC[0];
        int32_t temperature_x10 = mdeg / 100;
        if (temperature_x10 < AppContext_GetTemperatureMin_x10()) {
            temperature_x10 = AppContext_GetTemperatureMin_x10();
        }
        if (temperature_x10 > AppContext_GetTemperatureMax_x10()) {
            temperature_x10 = AppContext_GetTemperatureMax_x10();
        }
        AppContext_SetTemperatureValue_x10(temperature_x10);

        if (r.alarm[0] || r.alarm[1] || r.overtemp[0] || r.overtemp[1]) {
            if (!AppContext_GetSensorErrorSimulated()) {
                AppContext_SetSensorStatus(SENSOR_OUT_OF_RANGE);
            }
        }
    }
}
#else
static void drain_temperature_queue(void) {
    /* Simulator: mirror the setpoint so the measured value is a clean,
     * deterministic number that tracks the +/- buttons (no jitter). Keeps the
     * two home-screen numbers easy to read and evaluate in EEZ Studio. */
    AppContext_SetTemperatureValue_x10(AppContext_GetTemperatureSetpoint_x10());
}
#endif

static void evaluate_limits(void) {
    if (AppContext_GetProcessState() == PROCESS_STOPPED) {
        return;
    }

    int32_t v        = AppContext_GetTemperatureValue_x10();
    int32_t warn_th  = AppContext_GetTemperatureWarning_x10();
    int32_t alarm_th = AppContext_GetTemperatureAlarm_x10();

    process_state_t cur = AppContext_GetProcessState();

    if (v >= alarm_th && cur != PROCESS_ALARM) {
        AppAlarm_PushWithValue(APP_ALARM_ALARM, "TXT_LOG_TEMPERATURE_ABOVE_LIMIT", v);
        AppFeedback_Error();
        transition_to(PROCESS_ALARM);
    } else if (v >= warn_th && cur == PROCESS_RUNNING) {
        AppAlarm_PushWithValue(APP_ALARM_WARNING, "TXT_LOG_TEMPERATURE_WARNING", v);
        AppFeedback_Warning();
        transition_to(PROCESS_WARNING);
    } else if (v < warn_th && (cur == PROCESS_WARNING || cur == PROCESS_ALARM)) {
        /* Recovered: drop back to RUNNING but don't blare audio. */
        transition_to(PROCESS_RUNNING);
    }
}

/* ------------------------------------------------------------------------- */
/* Public API                                                                 */
/* ------------------------------------------------------------------------- */

void AppProcess_Init(void) {
    s_rgb_override_active = false;
    apply_rgb_for_state(AppContext_GetProcessState());

#ifdef EEZ_LVGL_SIMULATOR
    AppContext_SetTemperatureValue_x10(AppContext_GetTemperatureSetpoint_x10());
#endif
}

void AppProcess_Tick(void) {
    drain_temperature_queue();
    evaluate_limits();
}

void AppProcess_Start(void) {
    if (AppContext_GetProcessState() != PROCESS_STOPPED) {
        return;
    }
    AppAlarm_Push(APP_ALARM_INFO, "TXT_LOG_PROCESS_STARTED");
    AppFeedback_Start();
    transition_to(PROCESS_STARTING);
    /* For the demo, transition straight to RUNNING. A real product would
     * stay in STARTING until a setpoint-reached condition holds. */
    transition_to(PROCESS_RUNNING);
}

void AppProcess_Stop(void) {
    if (AppContext_GetProcessState() == PROCESS_STOPPED) {
        return;
    }
    AppAlarm_Push(APP_ALARM_INFO, "TXT_LOG_PROCESS_STOPPED");
    AppFeedback_Stop();
    transition_to(PROCESS_STOPPED);
}

bool AppProcess_IncTemperatureSetpoint(void) {
    int32_t before = AppContext_GetTemperatureSetpoint_x10();
    int32_t v = before + APP_PROCESS_TEMPERATURE_STEP_X10;
    AppContext_SetTemperatureSetpoint_x10(v);
    if (AppContext_GetTemperatureSetpoint_x10() == before) {
        return false;
    }
#ifdef EEZ_LVGL_SIMULATOR
    AppContext_SetTemperatureValue_x10(
        AppContext_GetTemperatureValue_x10() +
        (AppContext_GetTemperatureSetpoint_x10() - before));
#endif
    AppAlarm_PushWithValue(APP_ALARM_INFO, "TXT_LOG_SETPOINT_CHANGED",
                           AppContext_GetTemperatureSetpoint_x10());
    return true;
}

bool AppProcess_DecTemperatureSetpoint(void) {
    int32_t before = AppContext_GetTemperatureSetpoint_x10();
    int32_t v = before - APP_PROCESS_TEMPERATURE_STEP_X10;
    AppContext_SetTemperatureSetpoint_x10(v);
    if (AppContext_GetTemperatureSetpoint_x10() == before) {
        return false;
    }
#ifdef EEZ_LVGL_SIMULATOR
    AppContext_SetTemperatureValue_x10(
        AppContext_GetTemperatureValue_x10() +
        (AppContext_GetTemperatureSetpoint_x10() - before));
#endif
    AppAlarm_PushWithValue(APP_ALARM_INFO, "TXT_LOG_SETPOINT_CHANGED",
                           AppContext_GetTemperatureSetpoint_x10());
    return true;
}

void AppProcess_SelectMode(app_op_mode_t mode) {
    if (AppContext_GetOpMode() == mode) {
        return;
    }
    AppContext_SetOpMode(mode);
    AppAlarm_PushWithValue(APP_ALARM_INFO, "TXT_LOG_MODE_CHANGED", (int32_t)mode);
    AppFeedback_Confirm();
    /* Re-evaluate RGB: service mode forces purple regardless of process state. */
    apply_rgb_for_state(AppContext_GetProcessState());
}

void AppProcess_SimulateSensorError(void) {
    AppContext_SetSensorErrorSimulated(true);
    AppContext_SetSensorStatus(SENSOR_ERROR);
    AppAlarm_Push(APP_ALARM_ALARM, "TXT_LOG_SENSOR_ERROR_SIMULATED");
    AppFeedback_Error();
    if (AppContext_GetProcessState() == PROCESS_RUNNING ||
        AppContext_GetProcessState() == PROCESS_WARNING) {
        transition_to(PROCESS_ALARM);
    }
}

void AppProcess_ClearSensorError(void) {
    AppContext_SetSensorErrorSimulated(false);
    AppContext_SetSensorStatus(SENSOR_OK);
    AppAlarm_Push(APP_ALARM_INFO, "TXT_LOG_SENSOR_ERROR_CLEARED");
    AppFeedback_Confirm();
}

void AppProcess_SetRgbOverride(uint8_t r, uint8_t g, uint8_t b) {
    s_rgb_override_active = true;
    s_rgb_override_r = r;
    s_rgb_override_g = g;
    s_rgb_override_b = b;
    AppContext_SetRgbTarget(r, g, b);

#ifndef EEZ_LVGL_SIMULATOR
    if (SvcPowerState_GetMode() == SVC_POWER_STATE_ON) {
        uint32_t hex = ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
        (void)BspRgb_SetColorHex(hex, APP_PROCESS_DEFAULT_INTENSITY_PCT, 0U);
    }
#endif
}
