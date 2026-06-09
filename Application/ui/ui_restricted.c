/**
 * @file  ui_restricted.c
 * @brief Drives the EEZ-generated numpad user widget on settingscreen to
 *        gate access to the restricted submenu with password 2706.
 *
 * The EEZ project exports a reusable numpad user widget
 * containing the digit keys (objects.numpad__key0..key9), the backspace
 * key (numpad__keydel), the OK key (numpad__keyok), and a textarea that
 * displays the entered value (numpad__keypadinput). When the user picks
 * "Restricted Access" in the settings menu we
 *   1. create/show that widget directly on settingscreen,
 *   2. clear the keypad textarea,
 *   3. attach a single LV_EVENT_CLICKED handler to every key (each handler
 *      knows its own key by the user_data it was registered with),
 *   4. hide it again on leave so the detail stays out of view until reopened.
 *
 * Each key callback fires alongside the EEZ-registered action_keypadpress —
 * LVGL chains event callbacks. The original handler plays a click cue; ours
 * handles the actual digit-buffer maintenance and validation logic.
 *
 *   OK + correct password → enter g_node_restricted submenu, confirm tone.
 *   OK + wrong password   → back to settings root, error tone.
 *   Del on empty buffer   → back to settings root (acts as TXT_CANCEL).
 *
 * On leave we detach every event callback we added so re-entry doesn't
 * stack duplicates.
 */
#include "app_audio_feedback.h"
#include "fonts.h"
#include "languages.h"
#include "lvgl/lvgl.h"
#include "screens.h"
#include "settingsmenu.h"
#include "ui.h"
#include "ui_hw_compat.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* ------------------------------------------------------------------------- */
/* Configuration                                                              */
/* ------------------------------------------------------------------------- */
#define RA_PASSWORD            "2705"
#define RA_BUFFER_MAX          7U   /* matches numpad__keypadinput max_length */

/* user_data encoding for the key callback. void * can carry small integers
 * losslessly via uintptr_t. We use 0..9 for digits, 10 for backspace,
 * 11 for OK. Offset by +1 in the stored pointer so digit 0 doesn't look
 * like a NULL pointer. */
#define RA_UD_DIGIT(d)         ((void *)(uintptr_t)((uint32_t)(d) + 1U))
#define RA_UD_DEL              ((void *)(uintptr_t)11U)
#define RA_UD_OK               ((void *)(uintptr_t)12U)

/* ------------------------------------------------------------------------- */
/* State                                                                      */
/* ------------------------------------------------------------------------- */
static char     s_buf[RA_BUFFER_MAX + 1U];
static uint8_t  s_buf_len;
static bool     s_active;

/* ------------------------------------------------------------------------- */
/* Layout                                                                     */
/* ------------------------------------------------------------------------- */
#define RA_WIDGET_X            311
#define RA_WIDGET_Y            112
#define RA_WIDGET_W            179
#define RA_WIDGET_H            350

/* ------------------------------------------------------------------------- */
/* Textarea masking                                                           */
/* ------------------------------------------------------------------------- */
static void refresh_back_key_label(void) {
    lv_obj_t *label = objects.numpad__obj10;

    if (label == NULL) {
        return;
    }

    lv_label_set_text(label, "<");
}

static void refresh_textarea(void) {
    if (objects.numpad__keypadinput == NULL) return;
    char masked[RA_BUFFER_MAX + 1U];
    for (uint8_t i = 0; i < s_buf_len; ++i) masked[i] = '*';
    masked[s_buf_len] = '\0';
    lv_textarea_set_text(objects.numpad__keypadinput, masked);
    refresh_back_key_label();
}

static void clear_buffer(void) {
    memset(s_buf, 0, sizeof s_buf);
    s_buf_len = 0;
    refresh_textarea();
}

/* ------------------------------------------------------------------------- */
/* Key handler                                                                */
/* ------------------------------------------------------------------------- */
static void evaluate(void) {
    bool ok = (strcmp(s_buf, RA_PASSWORD) == 0);
    clear_buffer();
    if (ok) {
        AppFeedback_Confirm();
        SettingsMenu_LeaveScreen();
        SettingsMenu_EnterRestricted();
    } else {
        AppFeedback_Error();
        SettingsMenu_LeaveScreen();
        SettingsMenu_Back();
    }
    loadScreen(SCREEN_ID_SETTINGSCREEN);
}

static void cancel_and_leave(void) {
    clear_buffer();
    AppFeedback_Back();
    SettingsMenu_LeaveScreen();
    SettingsMenu_Back();
    loadScreen(SCREEN_ID_SETTINGSCREEN);
}

static void key_cb(lv_event_t *e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    uintptr_t which = (uintptr_t)lv_event_get_user_data(e);

    /* Digit slots are 1..10, encoding values 0..9. */
    if (which >= 1U && which <= 10U) {
        uint8_t digit = (uint8_t)(which - 1U);
        if (s_buf_len < RA_BUFFER_MAX) {
            s_buf[s_buf_len++] = (char)('0' + digit);
            s_buf[s_buf_len]   = '\0';
            refresh_textarea();
        }
        return;
    }
    if (which == (uintptr_t)RA_UD_DEL) {
        if (s_buf_len == 0U) {
            cancel_and_leave();
        } else {
            s_buf[--s_buf_len] = '\0';
            refresh_textarea();
        }
        return;
    }
    if (which == (uintptr_t)RA_UD_OK) {
        evaluate();
        return;
    }
}

/* ------------------------------------------------------------------------- */
/* Numpad event wiring                                                        */
/* ------------------------------------------------------------------------- */
static void attach_key(lv_obj_t *key, void *ud) {
    if (key != NULL) {
        lv_obj_add_event_cb(key, key_cb, LV_EVENT_CLICKED, ud);
    }
}

static void detach_key(lv_obj_t *key) {
    if (key != NULL) {
        (void)lv_obj_remove_event_cb(key, key_cb);
    }
}

static void wire_numpad_handlers(void) {
    /* Numpad digits — RA_UD_DIGIT(d) carries the digit value 0..9. */
    attach_key(objects.numpad__key0, RA_UD_DIGIT(0));
    attach_key(objects.numpad__key1, RA_UD_DIGIT(1));
    attach_key(objects.numpad__key2, RA_UD_DIGIT(2));
    attach_key(objects.numpad__key3, RA_UD_DIGIT(3));
    attach_key(objects.numpad__key4, RA_UD_DIGIT(4));
    attach_key(objects.numpad__key5, RA_UD_DIGIT(5));
    attach_key(objects.numpad__key6, RA_UD_DIGIT(6));
    attach_key(objects.numpad__key7, RA_UD_DIGIT(7));
    attach_key(objects.numpad__key8, RA_UD_DIGIT(8));
    attach_key(objects.numpad__key9, RA_UD_DIGIT(9));
    attach_key(objects.numpad__keydel, RA_UD_DEL);
    attach_key(objects.numpad__keyok,  RA_UD_OK);
}

static void unwire_numpad_handlers(void) {
    detach_key(objects.numpad__key0);
    detach_key(objects.numpad__key1);
    detach_key(objects.numpad__key2);
    detach_key(objects.numpad__key3);
    detach_key(objects.numpad__key4);
    detach_key(objects.numpad__key5);
    detach_key(objects.numpad__key6);
    detach_key(objects.numpad__key7);
    detach_key(objects.numpad__key8);
    detach_key(objects.numpad__key9);
    detach_key(objects.numpad__keydel);
    detach_key(objects.numpad__keyok);
}

/* ------------------------------------------------------------------------- */
/* Numpad widget lifecycle                                                    */
/* ------------------------------------------------------------------------- */
static void create_numpad_widget(void) {
    lv_obj_t *container;

    if (objects.settingscreen == NULL) {
        return;
    }

    if (objects.numpad == NULL) {
        container = lv_obj_create(objects.settingscreen);
        objects.numpad = container;
        create_user_widget_numpad(container, 43);
        lv_obj_add_flag(container, LV_OBJ_FLAG_HIDDEN);
    } else {
        container = objects.numpad;
        if (lv_obj_get_parent(container) != objects.settingscreen) {
            lv_obj_set_parent(container, objects.settingscreen);
        }
    }

    lv_obj_set_pos(container, RA_WIDGET_X, RA_WIDGET_Y);
    lv_obj_set_size(container, RA_WIDGET_W, RA_WIDGET_H);
    lv_obj_set_style_pad_left(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_remove_flag(container,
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
}

static void show_numpad_widget(void) {
    create_numpad_widget();
    if (objects.numpad != NULL) {
        lv_obj_move_foreground(objects.numpad);
        lv_obj_remove_flag(objects.numpad, LV_OBJ_FLAG_HIDDEN);
    }
}

static void hide_numpad_widget(void) {
    if (objects.numpad != NULL) {
        lv_obj_add_flag(objects.numpad, LV_OBJ_FLAG_HIDDEN);
    }
}

/* ------------------------------------------------------------------------- */
/* Lifecycle                                                                  */
/* ------------------------------------------------------------------------- */
void SettingsMenu_OnEnterRestrictedAccess(void) {
    if (s_active) return;

    if (objects.settingscreen == NULL) {
        return;
    }

    show_numpad_widget();
    if (objects.numpad == NULL) {
        return;
    }

    clear_buffer();
    wire_numpad_handlers();

    s_active = true;
}

void UiRestricted_LeaveScreen(void) {
    if (!s_active) return;
    unwire_numpad_handlers();
    clear_buffer();
    hide_numpad_widget();
    s_active = false;
}
