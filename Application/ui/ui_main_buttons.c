/**
 * @file  ui_main_buttons.c
 * @brief See ui_main_buttons.h.
 */
#include "ui_main_buttons.h"

#include "actions.h"          /* action_btn_main — symbol to remove */
#include "app_process.h"
#include "lvgl/lvgl.h"
#include "screens.h"
#include "ui_hw_compat.h"     /* UiAudio_Play* (firmware + simulator stubs) */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MAIN_REPEAT_PERIOD_MS  250U

/* user_data values that screens.c passes through the action callback. */
#define MAIN_WHICH_TEMPERATURE_MINUS  ((uintptr_t)3U)
#define MAIN_WHICH_TEMPERATURE_PLUS   ((uintptr_t)4U)
static lv_timer_t *s_repeat_timer;
static lv_obj_t   *s_repeat_target;
static uintptr_t   s_repeat_which;

static void play_adjustment_feedback(uintptr_t which, bool changed) {
    if (!changed) {
        /* Hit a range limit — give a soft click so the press feels
         * acknowledged but distinct from a real step. */
        UiAudio_PlayClick();
        return;
    }
    if (which == MAIN_WHICH_TEMPERATURE_MINUS) {
        UiAudio_PlayAdjustment(0);
    } else if (which == MAIN_WHICH_TEMPERATURE_PLUS) {
        UiAudio_PlayAdjustment(1);
    }
}

static void apply_adjustment(uintptr_t which) {
    bool changed = false;
    switch (which) {
        case MAIN_WHICH_TEMPERATURE_MINUS: changed = AppProcess_DecTemperatureSetpoint(); break;
        case MAIN_WHICH_TEMPERATURE_PLUS:  changed = AppProcess_IncTemperatureSetpoint(); break;
        default:
            UiAudio_PlayClick();
            return;
    }
    play_adjustment_feedback(which, changed);
}

static void stop_repeat(void) {
    if (s_repeat_timer != NULL) {
        lv_timer_delete(s_repeat_timer);
        s_repeat_timer = NULL;
    }
    s_repeat_target = NULL;
    s_repeat_which = 0U;
}

static void repeat_timer_cb(lv_timer_t *timer) {
    (void)timer;
    if (s_repeat_target == NULL) {
        stop_repeat();
        return;
    }
    apply_adjustment(s_repeat_which);
}

static void start_repeat(lv_obj_t *target, uintptr_t which) {
    stop_repeat();
    s_repeat_target = target;
    s_repeat_which  = which;
    s_repeat_timer  = lv_timer_create(repeat_timer_cb,
                                      MAIN_REPEAT_PERIOD_MS, NULL);
}

static void main_button_event_cb(lv_event_t *e) {
    lv_event_code_t code   = lv_event_get_code(e);
    lv_obj_t       *target = lv_event_get_target_obj(e);
    uintptr_t       which  = (uintptr_t)lv_event_get_user_data(e);

    if (code == LV_EVENT_PRESSED) {
        apply_adjustment(which);
        start_repeat(target, which);
        return;
    }

    if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        if (target == s_repeat_target) {
            stop_repeat();
        }
    }
}

static void rebind_button(lv_obj_t *btn, uintptr_t which) {
    if (btn == NULL) {
        return;
    }
    /* Drop the EEZ-registered LV_EVENT_PRESSED-only callback so it does not
     * double-fire alongside ours. */
    (void)lv_obj_remove_event_cb(btn, action_btn_main);
    lv_obj_add_event_cb(btn, main_button_event_cb, LV_EVENT_ALL, (void *)which);
}

static void sidebar_click_sound_cb(lv_event_t *e) {
    (void)e;
    UiAudio_PlayClick();
}

static void attach_sidebar_audio(lv_obj_t *btn) {
    if (btn == NULL) return;
    /* Additional callback that runs alongside the EEZ-registered
     * action_btn_side — adds the click sound without touching navigation. */
    lv_obj_add_event_cb(btn, sidebar_click_sound_cb, LV_EVENT_PRESSED, NULL);
}

void UiMainButtons_Init(void) {
    rebind_button(objects.set_temperature_minus, MAIN_WHICH_TEMPERATURE_MINUS);
    rebind_button(objects.set_temperature_plus,  MAIN_WHICH_TEMPERATURE_PLUS);

    attach_sidebar_audio(objects.leftsidebar__btn_home);
    attach_sidebar_audio(objects.leftsidebar__btn_parameter);
    attach_sidebar_audio(objects.leftsidebar__btn_settings);
}
