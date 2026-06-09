/**
 * @file  ui_topbar_clock.c
 * @brief Persistent wall-clock label parented to lv_layer_top so it shows on
 *        every screen (main, settings, parameters splash, etc.) without
 *        relying on the EEZ-managed lbtoptext.
 */
#include "ui_topbar_clock.h"

#include "fonts.h"
#include "lvgl/lvgl.h"
#include "screens.h"
#include "ui_hw_compat.h"

#define CLOCK_UPDATE_PERIOD_MS  1000U
#define CLOCK_X                 376
#define CLOCK_Y                 0

static lv_obj_t *s_label;
static uint32_t  s_next_update_tick;

#ifdef EEZ_LVGL_SIMULATOR
static Time_DateTime_t s_sim_now;
static int             s_sim_initialised;

static const uint8_t k_days_in_month[12] = {
    31U, 28U, 31U, 30U, 31U, 30U, 31U, 31U, 30U, 31U, 30U, 31U
};

static uint8_t days_in_month(uint16_t year, uint8_t month) {
    uint8_t d = k_days_in_month[month - 1U];
    if (month == 2U) {
        bool leap = ((year % 4U) == 0U && (year % 100U) != 0U) || ((year % 400U) == 0U);
        if (leap) d = 29U;
    }
    return d;
}

static void sim_advance_one_second(Time_DateTime_t *dt) {
    if (++dt->second < 60U) return;
    dt->second = 0U;
    if (++dt->minute < 60U) return;
    dt->minute = 0U;
    if (++dt->hour < 24U) return;
    dt->hour = 0U;
    if (++dt->day <= days_in_month(dt->year, dt->month)) return;
    dt->day = 1U;
    if (++dt->month <= 12U) return;
    dt->month = 1U;
    dt->year++;
}
#endif /* EEZ_LVGL_SIMULATOR */

void UiTopbarClock_Init(void) {
    if (s_label != NULL) {
        return;
    }
    s_label = lv_label_create(lv_layer_top());
    lv_obj_set_pos(s_label, CLOCK_X, CLOCK_Y);
    lv_obj_set_style_text_font(s_label, &ui_font_source_sans_sb_30,
                               LV_PART_MAIN | LV_STATE_DEFAULT);
    /* Background fully transparent so the label rides over whatever screen
     * happens to be loaded. */
    lv_obj_set_style_bg_opa(s_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* Don't intercept touches — the layer_top covers the whole display. */
    lv_obj_remove_flag(s_label,
                       LV_OBJ_FLAG_CLICKABLE |
                       LV_OBJ_FLAG_CLICK_FOCUSABLE |
                       LV_OBJ_FLAG_GESTURE_BUBBLE |
                       LV_OBJ_FLAG_SCROLLABLE);
    lv_label_set_text(s_label, " ");
}

void UiTopbarClock_OnThemeChange(bool dark) {
    if (s_label == NULL) return;
    uint32_t hex = dark ? 0xFFFFFFu : 0x000000u;
    lv_obj_set_style_text_color(s_label, lv_color_hex(hex),
                                LV_PART_MAIN | LV_STATE_DEFAULT);
}

void UiTopbarClock_Tick(void) {
    if (s_label == NULL) {
        return;
    }

    uint32_t now = lv_tick_get();
    if (s_next_update_tick != 0U && (int32_t)(now - s_next_update_tick) < 0) {
        return;
    }
    s_next_update_tick = now + CLOCK_UPDATE_PERIOD_MS;

    Time_DateTime_t dt;
#ifdef EEZ_LVGL_SIMULATOR
    if (!s_sim_initialised) {
        if (Time_GetDateTime(&s_sim_now) != TIME_OK) {
            s_sim_now = (Time_DateTime_t){ 2026U, 1U, 1U, 0U, 0U, 0U };
        }
        s_sim_initialised = 1;
    } else {
        sim_advance_one_second(&s_sim_now);
    }
    dt = s_sim_now;
#else
    if (Time_GetDateTime(&dt) != TIME_OK) {
        return;
    }
#endif

    char buf[24];
    lv_snprintf(buf, sizeof(buf), "%02u/%02u/%04u %02u:%02u:%02u",
                (unsigned)dt.day, (unsigned)dt.month, (unsigned)dt.year,
                (unsigned)dt.hour, (unsigned)dt.minute, (unsigned)dt.second);
    lv_label_set_text(s_label, buf);
}
