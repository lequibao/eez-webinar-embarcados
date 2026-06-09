/**
 * @file  ui_datetime.c
 * @brief Drives the EEZ-generated datetime user widget on settingscreen.
 *
 * The EEZ project exports a reusable date/time user widget: an lv_calendar
 * plus three lv_roller widgets (hour, minute, second). When the user picks
 * "Date and Time" in the settings menu we
 *   1. create that widget directly on settingscreen,
 *   2. load the current RTC value into the calendar + rollers,
 *   3. show an Apply button at the bottom of settingscreen.
 *
 * Apply commits the calendar+roller values back to the RTC and returns to
 * the settings menu. Leaving the panel (via Apply or any sidebar press)
 * hides the detail controls again so they stay out of view until explicitly
 * reopened.
 *
 * Storage backend:
 *   - Firmware build  : drv_time (RTC).
 *   - Simulator build : a static Time_DateTime_t inside ui_hw_compat.h.
 * Both expose Time_GetDateTime / Time_SetDateTime so this file is identical
 * across builds.
 */
#include "app_audio_feedback.h"
#include "fonts.h"
#include "languages.h"
#include "lvgl/lvgl.h"
#include "screens.h"
#include "settingsmenu.h"
#include "ui.h"
#include "ui_hw_compat.h"
#include "vars.h"

#include <stdbool.h>
#include <stdint.h>

/* ------------------------------------------------------------------------- */
/* Layout                                                                     */
/* ------------------------------------------------------------------------- */
/* Centre the Apply button within the settings content area (sidebar = 0..96,
 * so visible width is 704; centre x = 96 + (704 - 200) / 2 = 348). */
#define DT_APPLY_X       348
#define DT_APPLY_Y       408
#define DT_APPLY_W       200
#define DT_APPLY_H       54

#define DT_WIDGET_X      137
#define DT_WIDGET_Y      112
#define DT_WIDGET_W      620
#define DT_WIDGET_H      256
#define DT_WIDGET_START_INDEX 69

/* ------------------------------------------------------------------------- */
/* State                                                                      */
/* ------------------------------------------------------------------------- */
static lv_obj_t *s_apply_button;
static lv_obj_t *s_apply_label;
static bool      s_active;
static bool      s_have_selected_date;
static lv_calendar_date_t s_selected_date;

/* ------------------------------------------------------------------------- */
/* Roller helpers                                                             */
/* ------------------------------------------------------------------------- */
/* The minute / second rollers don't have named slots in the objects struct
 * (EEZ only exposed the hour roller as datetime__obj12). They sit as the
 * 3rd and 4th children of objects.datetime in the order calendar, hour,
 * minute, second — same order as their declaration in create_user_widget_datetime. */
static lv_obj_t *get_minute_roller(void) {
    if (objects.datetime == NULL) return NULL;
    return lv_obj_get_child(objects.datetime, 2);
}

static lv_obj_t *get_second_roller(void) {
    if (objects.datetime == NULL) return NULL;
    return lv_obj_get_child(objects.datetime, 3);
}

static void sync_calendar_highlight(void) {
    if (objects.datetime__wgcalendar == NULL || !s_have_selected_date) {
        return;
    }

    lv_calendar_set_highlighted_dates(objects.datetime__wgcalendar,
                                      &s_selected_date, 1U);
}

static void calendar_value_changed_cb(lv_event_t *e) {
    lv_obj_t *calendar;
    lv_obj_t *target;
    lv_obj_t *btnm;
    lv_calendar_date_t picked;

    if (lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED) {
        return;
    }

    calendar = lv_event_get_current_target_obj(e);
    target = lv_event_get_target_obj(e);
    btnm = lv_calendar_get_btnmatrix(calendar);

    /* Ignore header-dropdown month/year changes. We only want actual
     * day selections from the calendar's button matrix. */
    if (target != btnm) {
        return;
    }

    if (lv_calendar_get_pressed_date(calendar, &picked) != LV_RESULT_OK) {
        return;
    }

    s_selected_date = picked;
    s_have_selected_date = true;
    sync_calendar_highlight();
}

static void create_datetime_widget(void) {
    lv_obj_t *container;

    if (objects.settingscreen == NULL) {
        return;
    }

    if (objects.datetime == NULL) {
        container = lv_obj_create(objects.settingscreen);
        objects.datetime = container;
        create_user_widget_datetime(container, DT_WIDGET_START_INDEX);
        lv_obj_add_flag(container, LV_OBJ_FLAG_HIDDEN);
    } else {
        container = objects.datetime;
        if (lv_obj_get_parent(container) != objects.settingscreen) {
            lv_obj_set_parent(container, objects.settingscreen);
        }
    }

    lv_obj_set_pos(container, DT_WIDGET_X, DT_WIDGET_Y);
    lv_obj_set_size(container, DT_WIDGET_W, DT_WIDGET_H);
    lv_obj_set_style_pad_left(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_remove_flag(container,
                       LV_OBJ_FLAG_CLICKABLE |
                       LV_OBJ_FLAG_CLICK_FOCUSABLE |
                       LV_OBJ_FLAG_GESTURE_BUBBLE |
                       LV_OBJ_FLAG_PRESS_LOCK |
                       LV_OBJ_FLAG_SCROLLABLE |
                       LV_OBJ_FLAG_SCROLL_CHAIN_HOR |
                       LV_OBJ_FLAG_SCROLL_CHAIN_VER |
                       LV_OBJ_FLAG_SCROLL_ELASTIC |
                       LV_OBJ_FLAG_SCROLL_MOMENTUM |
                       LV_OBJ_FLAG_SCROLL_WITH_ARROW |
                       LV_OBJ_FLAG_SNAPPABLE);

    if (objects.datetime__wgcalendar != NULL) {
        (void)lv_obj_remove_event_cb(objects.datetime__wgcalendar,
                                     calendar_value_changed_cb);
        lv_obj_add_event_cb(objects.datetime__wgcalendar,
                            calendar_value_changed_cb,
                            LV_EVENT_VALUE_CHANGED, NULL);
    }
}

static void show_datetime_widget(void) {
    create_datetime_widget();
    if (objects.datetime != NULL) {
        lv_obj_move_foreground(objects.datetime);
        lv_obj_remove_flag(objects.datetime, LV_OBJ_FLAG_HIDDEN);
    }
}

static void hide_datetime_widget(void) {
    if (objects.datetime != NULL) {
        lv_obj_add_flag(objects.datetime, LV_OBJ_FLAG_HIDDEN);
    }
}

/* ------------------------------------------------------------------------- */
/* RTC <-> widget                                                             */
/* ------------------------------------------------------------------------- */
static void load_rtc_into_widget(void) {
    Time_DateTime_t dt;
    if (Time_GetDateTime(&dt) != TIME_OK) {
        dt = (Time_DateTime_t){ 2026U, 1U, 1U, 0U, 0U, 0U };
    }

    s_selected_date.year = (uint16_t)dt.year;
    s_selected_date.month = (uint8_t)dt.month;
    s_selected_date.day = (uint8_t)dt.day;
    s_have_selected_date = true;
    set_var_sethour((int32_t)dt.hour);
    set_var_setminute((int32_t)dt.minute);
    set_var_setsecond((int32_t)dt.second);

    if (objects.datetime__wgcalendar != NULL) {
        lv_calendar_set_today_date(objects.datetime__wgcalendar,
                                   dt.year, dt.month, dt.day);
        lv_calendar_set_month_shown(objects.datetime__wgcalendar,
                                    dt.year, dt.month);
        sync_calendar_highlight();
    }
    if (objects.datetime__obj12 != NULL) {
        lv_roller_set_selected(objects.datetime__obj12, dt.hour, LV_ANIM_OFF);
    }
    lv_obj_t *min_r = get_minute_roller();
    if (min_r != NULL) {
        lv_roller_set_selected(min_r, dt.minute, LV_ANIM_OFF);
    }
    lv_obj_t *sec_r = get_second_roller();
    if (sec_r != NULL) {
        lv_roller_set_selected(sec_r, dt.second, LV_ANIM_OFF);
    }
}

static void commit_widget_to_rtc(void) {
    Time_DateTime_t dt = (Time_DateTime_t){ 2026U, 1U, 1U, 0U, 0U, 0U };

    if (s_have_selected_date) {
        dt.year  = s_selected_date.year;
        dt.month = s_selected_date.month;
        dt.day   = s_selected_date.day;
    } else if (objects.datetime__wgcalendar != NULL) {
        const lv_calendar_date_t *today =
            lv_calendar_get_today_date(objects.datetime__wgcalendar);
        if (today != NULL) {
            dt.year  = today->year;
            dt.month = today->month;
            dt.day   = today->day;
        }
    }

    if (objects.datetime__obj12 != NULL) {
        dt.hour = (uint8_t)lv_roller_get_selected(objects.datetime__obj12);
        if (dt.hour > 23U) dt.hour = 23U;
    }
    lv_obj_t *min_r = get_minute_roller();
    if (min_r != NULL) {
        dt.minute = (uint8_t)lv_roller_get_selected(min_r);
        if (dt.minute > 59U) dt.minute = 59U;
    }
    lv_obj_t *sec_r = get_second_roller();
    if (sec_r != NULL) {
        dt.second = (uint8_t)lv_roller_get_selected(sec_r);
        if (dt.second > 59U) dt.second = 59U;
    }

    (void)Time_SetDateTime(&dt);
}

/* ------------------------------------------------------------------------- */
/* Apply button                                                               */
/* ------------------------------------------------------------------------- */
static void apply_cb(lv_event_t *e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    commit_widget_to_rtc();
    AppFeedback_Confirm();
    /* Tear our own widgets down first, then ascend from g_node_date_and_time
     * back to settings root, then make the settings screen visible again. */
    SettingsMenu_LeaveScreen();
    SettingsMenu_Back();
    loadScreen(SCREEN_ID_SETTINGSCREEN);
}

static void create_apply_button(void) {
    if (objects.settingscreen == NULL) return;

    if (s_apply_button == NULL) {
        s_apply_button = lv_button_create(objects.settingscreen);
        lv_obj_set_pos(s_apply_button, DT_APPLY_X, DT_APPLY_Y);
        lv_obj_set_size(s_apply_button, DT_APPLY_W, DT_APPLY_H);
        lv_obj_set_style_radius(s_apply_button, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(s_apply_button, lv_color_hex(0x2a6f2a),
                                  LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(s_apply_button, lv_color_hex(0x000000),
                                  LV_PART_MAIN | LV_STATE_PRESSED);
        lv_obj_set_style_border_width(s_apply_button, 0,
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_shadow_opa(s_apply_button, 0,
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_add_event_cb(s_apply_button, apply_cb, LV_EVENT_CLICKED, NULL);

        s_apply_label = lv_label_create(s_apply_button);
        lv_obj_set_style_text_color(s_apply_label, lv_color_hex(0xffffff),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(s_apply_label, &ui_font_source_sans_sb_30,
                                   LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    lv_label_set_text(s_apply_label, Languages_Translate("TXT_APPLY"));
    lv_obj_center(s_apply_label);
    lv_obj_remove_flag(s_apply_button, LV_OBJ_FLAG_HIDDEN);
}

static void hide_apply_button(void) {
    if (s_apply_button != NULL) {
        lv_obj_add_flag(s_apply_button, LV_OBJ_FLAG_HIDDEN);
    }
}

/* ------------------------------------------------------------------------- */
/* Lifecycle                                                                  */
/* ------------------------------------------------------------------------- */
void SettingsMenu_OnEnterDateAndTime(void) {
    if (s_active) return;

    if (objects.settingscreen == NULL) {
        return;
    }

    show_datetime_widget();
    if (objects.datetime == NULL) {
        return;
    }

    load_rtc_into_widget();
    create_apply_button();

    s_active = true;
}

void UiDatetime_LeaveScreen(void) {
    if (!s_active) return;
    hide_apply_button();
    hide_datetime_widget();
    s_have_selected_date = false;
    s_active = false;
}

void UiDatetime_Tick(void) {
    if (s_active && objects.datetime__obj12 != NULL) {
        tick_user_widget_datetime(DT_WIDGET_START_INDEX);
    }
}
