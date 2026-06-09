/**
 * @file  app_ui_binding.c
 * @brief Single choke point that copies app_context state into LVGL widgets.
 *
 * Run once per LVGL frame, after AppProcess_Tick. Writes directly to the
 * EEZ-generated `objects.*` widget tree — this project's EEZ export does not
 * wire screen-tick callbacks to the vars.c getters, so vars.c setters alone
 * would not surface anything on screen.
 *
 * Re-translation: when Languages_GetRevision() changes, we force a re-push of
 * everything that uses Languages_Translate so the user sees an immediate
 * relabel after a language switch.
 */
#include "app_ui_binding.h"

#include "app_context.h"
#include "languages.h"
#include "lvgl/lvgl.h"
#include "screens.h"
#include "vars.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static void format_whole(int32_t v_x10, char *out, uint32_t cap) {
    if (cap == 0U) return;
    int32_t whole = v_x10 / 10;
    (void)snprintf(out, cap, "%d", (int)whole);
}

static const char *state_text_key(process_state_t s) {
    switch (s) {
        case PROCESS_STOPPED:  return "TXT_STATE_STOPPED";
        case PROCESS_STARTING: return "TXT_STATE_STARTING";
        case PROCESS_RUNNING:  return "TXT_STATE_RUNNING";
        case PROCESS_PAUSED:   return "TXT_STATE_PAUSED";
        case PROCESS_WARNING:  return "TXT_STATE_WARNING";
        case PROCESS_ALARM:    return "TXT_STATE_ALARM";
        default:               return "";
    }
}

static uint32_t s_last_lang_revision = (uint32_t)-1;
static process_state_t s_last_state = (process_state_t)-1;

static int32_t s_last_temperature_value_x10    = INT32_MIN;
static int32_t s_last_temperature_setpoint_x10 = INT32_MIN;
static uint32_t s_last_rgb_hex = 0xFFFFFFFFu;

static void set_label_if_present(lv_obj_t *obj, const char *text) {
    if (obj != NULL && text != NULL) {
        lv_label_set_text(obj, text);
    }
}

void AppUi_PushToWidgets(void) {
    app_context_t ctx;
    AppContext_Snapshot(&ctx);

    uint32_t lang_rev   = Languages_GetRevision();
    bool relangify      = (lang_rev != s_last_lang_revision);
    bool state_changed  = (ctx.process_state != s_last_state);

    char buf[8];

    if (ctx.temperature_value_x10 != s_last_temperature_value_x10) {
        format_whole(ctx.temperature_value_x10, buf, sizeof buf);
        set_var_display_temperature(buf);
        set_label_if_present(objects.temperature_actual, buf);
        s_last_temperature_value_x10 = ctx.temperature_value_x10;
    }

    if (ctx.temperature_setpoint_x10 != s_last_temperature_setpoint_x10) {
        format_whole(ctx.temperature_setpoint_x10, buf, sizeof buf);
        set_var_display_temperature_setpoint(buf);
        set_label_if_present(objects.temperature_set, buf);
        s_last_temperature_setpoint_x10 = ctx.temperature_setpoint_x10;
    }

    {
        uint32_t rgb_hex = ((uint32_t)ctx.rgb_target_r << 16) |
                           ((uint32_t)ctx.rgb_target_g << 8) |
                           (uint32_t)ctx.rgb_target_b;
        if (objects.ledstatus != NULL && rgb_hex != s_last_rgb_hex) {
            lv_led_set_color(objects.ledstatus,
                             lv_color_make(ctx.rgb_target_r,
                                           ctx.rgb_target_g,
                                           ctx.rgb_target_b));
            lv_led_set_brightness(objects.ledstatus, 255);
            s_last_rgb_hex = rgb_hex;
        }
    }

    if (state_changed || relangify) {
        set_label_if_present(objects.txt_messagebox,
                             Languages_Translate(state_text_key(ctx.process_state)));
    }

    /* Home-screen captions follow the same translate-on-language-change pattern.
     * The EEZ screen tick never re-touches these labels, so pushing here on the
     * first frame and on every language switch is sufficient. */
    if (relangify) {
        set_label_if_present(objects.txt_temperature, Languages_Translate("TEMPERATURE"));
        set_label_if_present(objects.txt_setpoint,    Languages_Translate("SET"));
    }

    /* btn_start_stop's LV_EVENT_VALUE_CHANGED handles user-driven toggles;
     * re-force here when the FSM advances on its own (alarm escalation, etc.) */
    if (objects.btn_start_stop != NULL && state_changed) {
        bool should_be_checked = (ctx.process_state == PROCESS_RUNNING ||
                                  ctx.process_state == PROCESS_STARTING ||
                                  ctx.process_state == PROCESS_WARNING ||
                                  ctx.process_state == PROCESS_ALARM);
        set_var_display_status_running(should_be_checked);
        if (should_be_checked) {
            lv_obj_add_state(objects.btn_start_stop, LV_STATE_CHECKED);
        } else {
            lv_obj_remove_state(objects.btn_start_stop, LV_STATE_CHECKED);
        }
    }

    s_last_lang_revision = lang_rev;
    s_last_state = ctx.process_state;
}
