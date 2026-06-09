/**
 * @file  ui_alarms.c
 * @brief Renders the AppAlarm ring buffer as a scrollable list on the
 *        existing settingscreen.
 *
 * Triggered via a new SettingsMenu_OnEnterAlarmLog weak hook (declared in
 * settingsmenu.h, defaulted weakly in settingsmenu.c, overridden here).
 * Refreshes whenever AppAlarm_GetRevision() ticks — driven by the existing
 * SettingsMenu_Tick which is already called once per LVGL frame.
 */

#include "app_alarm_log.h"
#include "fonts.h"
#include "languages.h"
#include "lvgl/lvgl.h"
#include "screens.h"
#include "settingsmenu.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define ALARM_LIST_X      196
#define ALARM_LIST_Y      170
#define ALARM_LIST_W      560
#define ALARM_LIST_H      280
#define ALARM_LIST_VISIBLE 12U

static lv_obj_t *s_container;
static lv_obj_t *s_rows[ALARM_LIST_VISIBLE];
static bool      s_active;
static uint32_t  s_last_revision;
static uint32_t  s_last_lang_revision;

static uint32_t severity_color(app_alarm_severity_t s) {
    switch (s) {
        case APP_ALARM_INFO:    return 0xBEBEBE;
        case APP_ALARM_WARNING: return 0xF0C000;
        case APP_ALARM_ALARM:   return 0xE04040;
        default:                return 0xBEBEBE;
    }
}

static const char *severity_label(app_alarm_severity_t s) {
    switch (s) {
        case APP_ALARM_INFO:    return "INFO";
        case APP_ALARM_WARNING: return "WARN";
        case APP_ALARM_ALARM:   return "ALRM";
        default:                return "----";
    }
}

static void format_row(const app_alarm_entry_t *e, char *out, uint32_t cap) {
    /* Render timestamp as HH:MM:SS within the day (works for both RTC epoch
     * and lv_tick_get ms). */
    uint32_t total_s = e->timestamp;
    if (total_s > 100000U) {
        /* Looks like RTC epoch seconds */
        total_s %= 86400U;
    } else {
        /* lv_tick_get ms — convert to seconds */
        total_s /= 1000U;
        total_s %= 86400U;
    }
    uint32_t hh = total_s / 3600U;
    uint32_t mm = (total_s / 60U) % 60U;
    uint32_t ss = total_s % 60U;

    const char *txt = (e->text_key != NULL) ? Languages_Translate(e->text_key) : "";
    if (e->has_value) {
        (void)snprintf(out, cap, "%02u:%02u:%02u  %s  %s [%d]",
                       (unsigned)hh, (unsigned)mm, (unsigned)ss,
                       severity_label(e->severity), txt, (int)e->value);
    } else {
        (void)snprintf(out, cap, "%02u:%02u:%02u  %s  %s",
                       (unsigned)hh, (unsigned)mm, (unsigned)ss,
                       severity_label(e->severity), txt);
    }
}

static void rebuild_rows(void) {
    app_alarm_entry_t snapshot[ALARM_LIST_VISIBLE];
    uint32_t n = AppAlarm_Snapshot(snapshot, ALARM_LIST_VISIBLE);

    for (uint32_t i = 0; i < ALARM_LIST_VISIBLE; ++i) {
        if (s_rows[i] == NULL) {
            continue;
        }
        if (i < n) {
            char line[96];
            format_row(&snapshot[i], line, sizeof line);
            lv_label_set_text(s_rows[i], line);
            lv_obj_set_style_text_color(s_rows[i],
                                        lv_color_hex(severity_color(snapshot[i].severity)),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        } else {
            lv_label_set_text(s_rows[i], "");
        }
    }
}

void SettingsMenu_OnEnterAlarmLog(void) {
    if (objects.settingscreen == NULL || s_active) {
        return;
    }

    s_container = lv_obj_create(objects.settingscreen);
    lv_obj_set_pos(s_container, ALARM_LIST_X, ALARM_LIST_Y);
    lv_obj_set_size(s_container, ALARM_LIST_W, ALARM_LIST_H);
    lv_obj_set_style_bg_color(s_container, lv_color_hex(0x202020),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(s_container, lv_color_hex(0x404040),
                                  LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(s_container, 1,
                                  LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(s_container, 8,
                            LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_remove_flag(s_container, LV_OBJ_FLAG_SCROLLABLE);

    for (uint32_t i = 0; i < ALARM_LIST_VISIBLE; ++i) {
        lv_obj_t *row = lv_label_create(s_container);
        lv_obj_set_pos(row, 10, (int32_t)(8 + i * 22));
        lv_obj_set_size(row, ALARM_LIST_W - 20, 20);
        lv_obj_set_style_text_font(row, &ui_font_source_sans_sb_20,
                                   LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_long_mode(row, LV_LABEL_LONG_DOT);
        lv_label_set_text(row, "");
        s_rows[i] = row;
    }

    s_last_revision      = (uint32_t)-1;
    s_last_lang_revision = (uint32_t)-1;
    s_active = true;
    rebuild_rows();
    s_last_revision      = AppAlarm_GetRevision();
    s_last_lang_revision = Languages_GetRevision();
}

void UiAlarms_LeaveScreen(void) {
    if (!s_active) {
        return;
    }
    if (s_container != NULL) {
        lv_obj_delete(s_container);
    }
    s_container = NULL;
    for (uint32_t i = 0; i < ALARM_LIST_VISIBLE; ++i) {
        s_rows[i] = NULL;
    }
    s_active = false;
}

void UiAlarms_Tick(void) {
    if (!s_active) {
        return;
    }
    uint32_t rev      = AppAlarm_GetRevision();
    uint32_t lang_rev = Languages_GetRevision();
    if (rev != s_last_revision || lang_rev != s_last_lang_revision) {
        rebuild_rows();
        s_last_revision      = rev;
        s_last_lang_revision = lang_rev;
    }
}
