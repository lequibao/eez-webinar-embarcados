/**
 * @file  app_alarm_log.h
 * @brief Ring buffer of process events for the demo's alarms/status screen.
 *
 * The log holds up to APP_ALARM_LOG_CAPACITY entries. When the buffer is full,
 * the oldest entry is overwritten. Each entry stores a translation key — the
 * UI is expected to feed it through Languages_Translate() at render time.
 *
 * Timestamps come from the RTC cache (SVC_Time_GetCachedEpoch) on hardware and
 * from lv_tick_get() on the simulator. Both are uint32_t and monotonically
 * non-decreasing, but only the RTC value is wall-clock-meaningful — the UI
 * formats it as "HH:MM:SS since boot" rather than calendar time.
 */
#ifndef APPLICATION_UI_APP_ALARM_LOG_H
#define APPLICATION_UI_APP_ALARM_LOG_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define APP_ALARM_LOG_CAPACITY 32U

typedef enum {
    APP_ALARM_INFO = 0,
    APP_ALARM_WARNING,
    APP_ALARM_ALARM
} app_alarm_severity_t;

typedef struct {
    uint32_t              timestamp;   /* RTC epoch on HW, lv_tick on sim */
    app_alarm_severity_t  severity;
    const char           *text_key;    /* feed through Languages_Translate */
    int32_t               value;       /* optional numeric payload */
    bool                  has_value;
} app_alarm_entry_t;

void   AppAlarm_Init(void);
void   AppAlarm_Push(app_alarm_severity_t severity, const char *text_key);
void   AppAlarm_PushWithValue(app_alarm_severity_t severity,
                              const char *text_key,
                              int32_t value);

/* Snapshot the most recent `max_entries` entries (newest first) into `out`.
 * Returns the number of entries actually copied. */
uint32_t AppAlarm_Snapshot(app_alarm_entry_t *out, uint32_t max_entries);

/* Monotonically increasing counter — change in the value implies new entries
 * have been pushed since the last call. Lets the UI redraw only when needed. */
uint32_t AppAlarm_GetRevision(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_UI_APP_ALARM_LOG_H */
