/**
 * @file actions.c
 * @brief EEZ Studio action callbacks for the demo build.
 *
 * EEZ-generated screens.c references these symbols, so every callback
 * declared in actions.h must exist with a matching signature. The demo
 * wires them to the navigation helpers in settingsmenu.c plus the
 * brightness slider host in ui_brightness.c.
 */
#include "actions.h"
#include "app_process.h"
#include "settingsmenu.h"
#include "ui.h"
#include "vars.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifndef EEZ_LVGL_SIMULATOR
#include "bsp_led.h"
#include "ui_audio_player.h"
#else
#include "ui_hw_compat.h"
#endif

#define SETTINGS_BTN_USERDATA_1 ((uintptr_t)1U)
#define SETTINGS_BTN_USERDATA_2 ((uintptr_t)2U)
#define SETTINGS_BTN_USERDATA_3 ((uintptr_t)3U)
#define SETTINGS_BTN_USERDATA_4 ((uintptr_t)4U)
#define SETTINGS_BTN_USERDATA_5 ((uintptr_t)5U)
#define SETTINGS_BTN_USERDATA_6 ((uintptr_t)6U)
#define SETTINGS_BTN_USERDATA_7 ((uintptr_t)7U)
#define SETTINGS_BTN_USERDATA_8 ((uintptr_t)8U)
#define SETTINGS_BTN_USERDATA_BACK ((uintptr_t)10U)

static lv_obj_t *find_slider_target(lv_obj_t *target) {
    if (target == NULL) {
        return NULL;
    }
    if (lv_obj_check_type(target, &lv_slider_class)) {
        return target;
    }
    uint32_t child_count = lv_obj_get_child_count(target);
    for (uint32_t i = 0; i < child_count; ++i) {
        lv_obj_t *child = lv_obj_get_child(target, (int32_t)i);
        if (lv_obj_check_type(child, &lv_slider_class)) {
            return child;
        }
    }
    return NULL;
}

static void update_brightness_from_event(lv_event_t *e) {
    lv_obj_t *slider = find_slider_target(lv_event_get_target_obj(e));
    if (slider == NULL) {
        return;
    }
    SettingsMenu_ApplyBrightnessPercent((uint8_t)lv_slider_get_value(slider));
}

void action_btn_start_stop(lv_event_t* e) {
    (void)e;

    if (AppContext_GetProcessState() == PROCESS_STOPPED) {
        AppProcess_Start();
    } else {
        AppProcess_Stop();
    }
}

void action_keypadpress(lv_event_t* e) {
    (void)e;
    UiAudio_PlayClick();
}

void action_btn_side(lv_event_t* e) {
    /* Sidebar buttons pass their target screen index via user_data:
     *   0 = btnHome, 1 = btnParameter, 2 = btnSettings. */
    uintptr_t which = (uintptr_t)lv_event_get_user_data(e);

    switch (which) {
        case 0:
            SettingsMenu_LeaveScreen();
            SettingsMenu_SetSidebarSelection((uint8_t)which);
            loadScreen(SCREEN_ID_MAINSCREEN);
            break;
        case 1:
            SettingsMenu_LeaveScreen();
            SettingsMenu_SetSidebarSelection((uint8_t)which);
            ParametersMenu_OpenRoot();
            loadScreen(SCREEN_ID_SETTINGSCREEN);
            break;
        case 2:
            SettingsMenu_LeaveScreen();
            SettingsMenu_SetSidebarSelection((uint8_t)which);
            SettingsMenu_OpenRoot();
            loadScreen(SCREEN_ID_SETTINGSCREEN);
            break;
        default:
            break;
    }
}

void action_btn_main(lv_event_t* e) {
    uintptr_t which = (uintptr_t)lv_event_get_user_data(e);

    switch (which) {
        case 3:
            AppProcess_DecTemperatureSetpoint();
            break;
        case 4:
            AppProcess_IncTemperatureSetpoint();
            break;
        default:
            UiAudio_PlayClick();
            break;
    }
}

void action_btn_settings(lv_event_t *e) {
    uintptr_t which = (uintptr_t)lv_event_get_user_data(e);

    switch (which) {
        case SETTINGS_BTN_USERDATA_1:
            UiAudio_PlaySelect();
            SettingsMenu_HandleButton(SETTINGSMENU_BUTTON_INDEX_1);
            break;
        case SETTINGS_BTN_USERDATA_2:
            UiAudio_PlaySelect();
            SettingsMenu_HandleButton(SETTINGSMENU_BUTTON_INDEX_2);
            break;
        case SETTINGS_BTN_USERDATA_3:
            UiAudio_PlaySelect();
            SettingsMenu_HandleButton(SETTINGSMENU_BUTTON_INDEX_3);
            break;
        case SETTINGS_BTN_USERDATA_4:
            UiAudio_PlaySelect();
            SettingsMenu_HandleButton(SETTINGSMENU_BUTTON_INDEX_4);
            break;
        case SETTINGS_BTN_USERDATA_5:
            UiAudio_PlaySelect();
            SettingsMenu_HandleButton(SETTINGSMENU_BUTTON_INDEX_5);
            break;
        case SETTINGS_BTN_USERDATA_6:
            UiAudio_PlaySelect();
            SettingsMenu_HandleButton(SETTINGSMENU_BUTTON_INDEX_6);
            break;
        case SETTINGS_BTN_USERDATA_7:
            UiAudio_PlaySelect();
            SettingsMenu_HandleButton(SETTINGSMENU_BUTTON_INDEX_7);
            break;
        case SETTINGS_BTN_USERDATA_8:
            UiAudio_PlaySelect();
            SettingsMenu_HandleButton(SETTINGSMENU_BUTTON_INDEX_8);
            break;
        case SETTINGS_BTN_USERDATA_BACK:
            UiAudio_PlayBack();
            SettingsMenu_LeaveScreen();
            SettingsMenu_Back();
            break;
        default:
            break;
    }
}

void action_btn_slider(lv_event_t *e) {
    if (UiSliderHost_HandleButtonEvent(e)) {
        return;
    }
}

void action_slbrightnessupdate(lv_event_t *e) {
    if (UiSliderHost_HandleSliderEvent(e)) {
        return;
    }
    update_brightness_from_event(e);
}

void action_slupdate(lv_event_t *e) {
    if (UiSliderHost_HandleSliderEvent(e)) {
        return;
    }
}