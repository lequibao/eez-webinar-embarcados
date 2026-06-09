/**
 * @file  app_alarm_log.c
 * @brief Fixed-capacity ring buffer of process events.
 *
 * Storage strategy: a flat array plus a write index and a count. When the
 * buffer fills, new pushes overwrite the oldest entry and `head` advances
 * one slot — `count` saturates at APP_ALARM_LOG_CAPACITY.
 *
 * Timestamps come from a different source per build flavour:
 *   - Real firmware: SVC_Time_GetCachedEpoch() (RTC epoch, mutex-guarded)
 *   - EEZ Studio simulator: lv_tick_get() (ms-since-boot, good enough for demo)
 */
#include "app_alarm_log.h"

#include <stddef.h>
#include <string.h>

#ifndef EEZ_LVGL_SIMULATOR
#include "svc_time_monitor.h"
#else
#include "lvgl/lvgl.h"
#endif

static app_alarm_entry_t s_entries[APP_ALARM_LOG_CAPACITY];
static uint32_t          s_head;       /* next write slot */
static uint32_t          s_count;
static uint32_t          s_revision;

static uint32_t now_timestamp(void) {
#ifndef EEZ_LVGL_SIMULATOR
    return SVC_Time_GetCachedEpoch();
#else
    return (uint32_t)lv_tick_get();
#endif
}

void AppAlarm_Init(void) {
    memset(s_entries, 0, sizeof(s_entries));
    s_head     = 0U;
    s_count    = 0U;
    s_revision = 0U;
}

static void push_internal(app_alarm_severity_t severity,
                          const char *text_key,
                          int32_t value,
                          bool has_value) {
    app_alarm_entry_t *e = &s_entries[s_head];

    e->timestamp = now_timestamp();
    e->severity  = severity;
    e->text_key  = text_key;
    e->value     = value;
    e->has_value = has_value;

    s_head = (s_head + 1U) % APP_ALARM_LOG_CAPACITY;
    if (s_count < APP_ALARM_LOG_CAPACITY) {
        ++s_count;
    }
    ++s_revision;
}

void AppAlarm_Push(app_alarm_severity_t severity, const char *text_key) {
    push_internal(severity, text_key, 0, false);
}

void AppAlarm_PushWithValue(app_alarm_severity_t severity,
                            const char *text_key,
                            int32_t value) {
    push_internal(severity, text_key, value, true);
}

uint32_t AppAlarm_Snapshot(app_alarm_entry_t *out, uint32_t max_entries) {
    uint32_t produced = 0U;
    uint32_t i;
    uint32_t slot;

    if (out == NULL || max_entries == 0U || s_count == 0U) {
        return 0U;
    }

    /* Walk backwards from the most-recently-written slot. s_head points to
     * the next write location, so the last written entry sits at head-1. */
    for (i = 0U; i < s_count && produced < max_entries; ++i) {
        slot = (s_head + APP_ALARM_LOG_CAPACITY - 1U - i) % APP_ALARM_LOG_CAPACITY;
        out[produced++] = s_entries[slot];
    }
    return produced;
}

uint32_t AppAlarm_GetRevision(void) {
    return s_revision;
}
