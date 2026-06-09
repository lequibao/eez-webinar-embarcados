#include "settingsmenu.h"
#include "actions.h"
#include "app_alarm_log.h"
#include "app_audio_feedback.h"
#include "app_context.h"
#include "images.h"
#include "languages.h"
#include "styles.h"

#include "screens.h"
#include "ui.h"
#include "ui_hw_compat.h"
#include "ui_parameters_splash.h"
#include "ui_theme.h"

/* Demo build: profile backend stubbed. Selection state lives in static
 * variables; nothing is committed to flash. */
static uint8_t s_demo_profile = 0U;

#include <lvgl/lvgl.h>
#include <stdbool.h>
#include <stdint.h>

#ifndef __weak
#define __weak __attribute__((weak))
#endif

#ifndef SETTINGS_MENU_TR
#define SETTINGS_MENU_TR(key) Languages_Translate((key))
#endif

typedef enum {
    SETTINGSMENU_ITEM_EMPTY = 0,
    SETTINGSMENU_ITEM_SUBMENU,
    SETTINGSMENU_ITEM_ACTION
} settingsmenu_item_type_t;

typedef enum {
    SETTINGSMENU_SELECTION_NONE = 0,
    SETTINGSMENU_SELECTION_SINGLE,
    SETTINGSMENU_SELECTION_MULTI
} settingsmenu_selection_mode_t;

typedef enum {
    SETTINGSMENU_DOMAIN_SETTINGS = 0,
    SETTINGSMENU_DOMAIN_PARAMETERS
} settingsmenu_domain_t;

typedef struct menu_node menu_node_t;
typedef void (*settingsmenu_action_cb_t)(void);
typedef bool (*settingsmenu_selection_state_cb_t)(uint32_t selection_value);
typedef void (*settingsmenu_selection_activate_cb_t)(uint32_t selection_value,
                                                     bool currently_selected);

typedef struct {
    const char *text_key;
    settingsmenu_item_type_t type;
    const menu_node_t *submenu;
    settingsmenu_action_cb_t action;
    bool selectable;
    uint32_t selection_value;
} menu_item_t;

struct menu_node {
    const char *title_key;
    const menu_node_t *parent;
    menu_item_t items[MENU_BUTTON_COUNT];
    settingsmenu_selection_mode_t selection_mode;
    settingsmenu_selection_state_cb_t selection_is_selected;
    settingsmenu_selection_activate_cb_t selection_activate;
};

#define MENU_ITEM_EMPTY() \
    { NULL, SETTINGSMENU_ITEM_EMPTY, NULL, NULL, false, 0U }
#define MENU_ITEM_SUBMENU(k, n) \
    { (k), SETTINGSMENU_ITEM_SUBMENU, (n), NULL, false, 0U }
#define MENU_ITEM_ACTION(k, a) \
    { (k), SETTINGSMENU_ITEM_ACTION, NULL, (a), false, 0U }
#define MENU_ITEM_SELECTABLE(k, v) \
    { (k), SETTINGSMENU_ITEM_ACTION, NULL, NULL, true, (v) }

static lv_obj_t *s_buttons[MENU_BUTTON_COUNT];
static lv_obj_t *s_labels[MENU_BUTTON_COUNT];
static lv_obj_t *s_title_label;
static const menu_node_t *s_current_menu;
static settingsmenu_domain_t s_active_domain;
static bool s_initialized;

static bool SettingsMenu_IsLanguageSelected(uint32_t selection_value);
static void SettingsMenu_ActivateLanguageSelection(uint32_t selection_value,
                                                   bool currently_selected);
static bool ParametersMenu_IsOperatingProfileSelected(uint32_t selection_value);
static void ParametersMenu_ActivateOperatingProfileSelection(uint32_t selection_value,
                                                             bool currently_selected);

static UiSliderHost *UiSliderHost_FindFromObject(lv_obj_t *obj) {
    while (obj != NULL) {
        UiSliderHost *host = (UiSliderHost *)lv_obj_get_user_data(obj);
        if (host != NULL) {
            return host;
        }
        obj = lv_obj_get_parent(obj);
    }

    return NULL;
}

static void UiSliderHost_ApplyVisualStyle(lv_obj_t *container) {
    lv_obj_set_style_pad_left(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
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

void UiSliderHost_Init(UiSliderHost *host,
                       int32_t min_value,
                       int32_t max_value,
                       int32_t step,
                       UiSliderHost_GetValueFn get_value,
                       UiSliderHost_SetValueFn set_value,
                       void *context) {
    if (host == NULL) {
        return;
    }

    host->container = NULL;
    host->slider = NULL;
    host->minus_button = NULL;
    host->plus_button = NULL;
    host->min_value = min_value;
    host->max_value = max_value;
    host->step = step;
    host->get_value = get_value;
    host->set_value = set_value;
    host->context = context;
    host->sync_in_progress = false;
}

bool UiSliderHost_Create(UiSliderHost *host,
                         lv_obj_t *parent,
                         lv_coord_t x,
                         lv_coord_t y) {
    lv_obj_t *container;
    lv_obj_t *slider;
    lv_obj_t *button;

    if (host == NULL || parent == NULL) {
        return false;
    }

    UiSliderHost_Destroy(host);

    container = lv_obj_create(parent);
    host->container = container;
    lv_obj_set_pos(container, x, y);
    lv_obj_set_size(container, 405, 67);
    lv_obj_set_user_data(container, host);
    UiSliderHost_ApplyVisualStyle(container);

    slider = lv_slider_create(container);
    host->slider = slider;
    lv_obj_set_pos(slider, 62, 0);
    lv_obj_set_size(slider, 281, 67);
    lv_slider_set_range(slider, host->min_value, host->max_value);
    lv_slider_set_value(slider, host->min_value, LV_ANIM_OFF);
    lv_obj_add_event_cb(slider, action_slupdate, LV_EVENT_VALUE_CHANGED, host);
    lv_obj_remove_flag(slider,
                       LV_OBJ_FLAG_CLICK_FOCUSABLE |
                       LV_OBJ_FLAG_GESTURE_BUBBLE |
                       LV_OBJ_FLAG_SCROLL_CHAIN_VER |
                       LV_OBJ_FLAG_SCROLL_ELASTIC |
                       LV_OBJ_FLAG_SCROLL_MOMENTUM |
                       LV_OBJ_FLAG_SCROLL_ON_FOCUS |
                       LV_OBJ_FLAG_SCROLL_WITH_ARROW |
                       LV_OBJ_FLAG_SNAPPABLE);
    lv_obj_set_style_bg_opa(slider, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(slider, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(slider, 0, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(slider, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(slider, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(slider, lv_color_hex(0x000000),
                                  LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(slider, -1, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* Track / indicator colours follow the active theme. */
    UiTheme_StyleSlider(slider);

    {
        lv_obj_t *image = lv_image_create(slider);
        host->sliderholder_image = image;
        lv_obj_set_pos(image, 0, 0);
        lv_obj_set_size(image, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        UiTheme_StyleSliderholder(image);
    }

    button = lv_imagebutton_create(container);
    host->minus_button = button;
    lv_obj_set_pos(button, 0, 8);
    lv_obj_set_size(button, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    UiTheme_StyleSliderPlusMinusButton(button, false);
    lv_obj_add_event_cb(button, action_btn_slider, LV_EVENT_PRESSED, (void *)1);
    lv_obj_remove_flag(button,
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

    button = lv_imagebutton_create(container);
    host->plus_button = button;
    lv_obj_set_pos(button, 354, 9);
    lv_obj_set_size(button, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    UiTheme_StyleSliderPlusMinusButton(button, true);
    lv_obj_add_event_cb(button, action_btn_slider, LV_EVENT_PRESSED, (void *)2);
    lv_obj_remove_flag(button,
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

    UiSliderHost_Sync(host);
    return true;
}

void UiSliderHost_Destroy(UiSliderHost *host) {
    if (host == NULL) {
        return;
    }

    if (host->container != NULL) {
        lv_obj_delete(host->container);
    }

    host->container = NULL;
    host->slider = NULL;
    host->sliderholder_image = NULL;
    host->minus_button = NULL;
    host->plus_button = NULL;
    host->sync_in_progress = false;
}

void UiSliderHost_Sync(UiSliderHost *host) {
    int32_t value;

    if (host == NULL || host->slider == NULL || host->get_value == NULL) {
        return;
    }

    value = host->get_value(host->context);
    if (value < host->min_value) {
        value = host->min_value;
    } else if (value > host->max_value) {
        value = host->max_value;
    }

    if (lv_slider_get_value(host->slider) == value) {
        return;
    }

    host->sync_in_progress = true;
    lv_slider_set_value(host->slider, value, LV_ANIM_OFF);
    host->sync_in_progress = false;
}

bool UiSliderHost_HandleSliderEvent(lv_event_t *e) {
    UiSliderHost *host;
    lv_obj_t *target;

    if (e == NULL) {
        return false;
    }

    host = (UiSliderHost *)lv_event_get_user_data(e);
    target = lv_event_get_target_obj(e);

    if (host == NULL) {
        host = UiSliderHost_FindFromObject(target);
    }

    if (host == NULL || host->slider == NULL || host->set_value == NULL) {
        return false;
    }

    if (host->sync_in_progress || target != host->slider) {
        return true;
    }

    host->set_value(lv_slider_get_value(host->slider), host->context);
    return true;
}

bool UiSliderHost_HandleButtonEvent(lv_event_t *e) {
    UiSliderHost *host;
    int32_t value;
    uintptr_t which;

    if (e == NULL) {
        return false;
    }

    host = UiSliderHost_FindFromObject(lv_event_get_target_obj(e));
    if (host == NULL || host->slider == NULL) {
        return false;
    }

    which = (uintptr_t)lv_event_get_user_data(e);
    value = lv_slider_get_value(host->slider);

    if (which == 1U) {
        value -= host->step;
    } else if (which == 2U) {
        value += host->step;
    } else {
        return true;
    }

    if (value < host->min_value) {
        value = host->min_value;
    } else if (value > host->max_value) {
        value = host->max_value;
    }

    host->sync_in_progress = true;
    lv_slider_set_value(host->slider, value, LV_ANIM_OFF);
    host->sync_in_progress = false;

    if (host->set_value != NULL) {
        host->set_value(value, host->context);
    }

    return true;
}

static const menu_node_t g_node_settings_root;
static const menu_node_t g_node_language;
static const menu_node_t g_node_display_brightness;
static const menu_node_t g_node_date_and_time;
static const menu_node_t g_node_audio_volume;
static const menu_node_t g_node_restricted_access;
static const menu_node_t g_node_restricted;
static const menu_node_t g_node_alarms;
static const menu_node_t g_node_about;
static const menu_node_t g_node_parameters_root;
static menu_node_t g_node_parameters_operating_profile;
static const menu_node_t g_node_parameters_blank;
static const menu_node_t g_node_parameters_audio_volume;

static const menu_node_t g_node_settings_root = {
    "TXT_SETTINGS",
    NULL,
    {
        MENU_ITEM_SUBMENU("TXT_LANGUAGE", &g_node_language),
        MENU_ITEM_SUBMENU("TXT_DISPLAY_BRIGHTNESS", &g_node_display_brightness),
        MENU_ITEM_SUBMENU("TXT_DATE_AND_TIME", &g_node_date_and_time),
        MENU_ITEM_SUBMENU("TXT_AUDIO_VOLUME", &g_node_audio_volume),
        MENU_ITEM_SUBMENU("TXT_RESTRICTED_ACCESS", &g_node_restricted_access),
        MENU_ITEM_SUBMENU("TXT_ALARMS", &g_node_alarms),
        MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_NONE,
    NULL,
    NULL
};

static const menu_node_t g_node_language = {
    "TXT_LANGUAGE",
    &g_node_settings_root,
    {
        MENU_ITEM_SELECTABLE("TXT_ENGLISH", (uint32_t)UI_LANGUAGE_ENGLISH),
        MENU_ITEM_SELECTABLE("TXT_PORTUGUESE", (uint32_t)UI_LANGUAGE_PORTUGUESE),
        MENU_ITEM_SELECTABLE("TXT_SPANISH", (uint32_t)UI_LANGUAGE_SPANISH),
        MENU_ITEM_SELECTABLE("TXT_RUSSIAN", (uint32_t)UI_LANGUAGE_RUSSIAN),
        MENU_ITEM_SELECTABLE("TXT_GERMAN", (uint32_t)UI_LANGUAGE_GERMAN),
        MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_SINGLE,
    SettingsMenu_IsLanguageSelected,
    SettingsMenu_ActivateLanguageSelection
};

/* The four detail-view leaves below all have empty item arrays so that
 * SettingsMenu_NodeHasVisibleItems() returns false on entry, which is the
 * trigger for SettingsMenu_InvokeOnEnterHook → the handwritten detail UI
 * (slider, datetime editor, numpad, alarm log, about card). */
static const menu_node_t g_node_display_brightness = {
    "TXT_DISPLAY_BRIGHTNESS",
    &g_node_settings_root,
    {
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_NONE,
    NULL,
    NULL
};

static const menu_node_t g_node_date_and_time = {
    "TXT_DATE_AND_TIME",
    &g_node_settings_root,
    {
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_NONE,
    NULL,
    NULL
};

static const menu_node_t g_node_audio_volume = {
    "TXT_AUDIO_VOLUME",
    &g_node_settings_root,
    {
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_NONE,
    NULL,
    NULL
};

/* Restricted access node: empty items → triggers OnEnterRestrictedAccess,
 * which spawns the numpad. On correct password the numpad code calls
 * SettingsMenu_EnterRestrictedSubmenu() to advance to g_node_restricted. */
static const menu_node_t g_node_restricted_access = {
    "TXT_RESTRICTED_ACCESS",
    &g_node_settings_root,
    {
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_NONE,
    NULL,
    NULL
};

/* The post-password submenu. Parent points back to settings_root so the
 * back arrow takes the user out of restricted territory, not back into the
 * password gate. Items are placeholders the integrator can fill in. */
static const menu_node_t g_node_restricted = {
    "TXT_RESTRICTED",
    &g_node_settings_root,
    {
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_NONE,
    NULL,
    NULL
};

static const menu_node_t g_node_alarms = {
    "TXT_ALARMS",
    &g_node_settings_root,
    {
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_NONE,
    NULL,
    NULL
};

static const menu_node_t g_node_about = {
    "TXT_ABOUT",
    &g_node_settings_root,
    {
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_NONE,
    NULL,
    NULL
};

static const menu_node_t g_node_parameters_root = {
    "TXT_PARAMETERS",
    NULL,
    {
        MENU_ITEM_SUBMENU("TXT_OPERATING_PROFILE", &g_node_parameters_operating_profile),
        MENU_ITEM_SUBMENU("TXT_BLANK", &g_node_parameters_blank),
        MENU_ITEM_SUBMENU("TXT_AUDIO_VOLUME", &g_node_parameters_audio_volume),
        MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_NONE,
    NULL,
    NULL
};

static menu_node_t g_node_parameters_operating_profile = {
    "TXT_OPERATING_PROFILE",
    &g_node_parameters_root,
    {
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_SINGLE,
    ParametersMenu_IsOperatingProfileSelected,
    ParametersMenu_ActivateOperatingProfileSelection
};

static const menu_node_t g_node_parameters_blank = {
    "TXT_BLANK",
    &g_node_parameters_root,
    {
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_NONE,
    NULL,
    NULL
};

static const menu_node_t g_node_parameters_audio_volume = {
    "TXT_AUDIO_VOLUME",
    &g_node_parameters_root,
    {
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(),
        MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY(), MENU_ITEM_EMPTY()
    },
    SETTINGSMENU_SELECTION_NONE,
    NULL,
    NULL
};

static void SettingsMenu_BindObjects(void) {
    s_buttons[0] = objects.btsettings1;
    s_buttons[1] = objects.btsettings2;
    s_buttons[2] = objects.btsettings3;
    s_buttons[3] = objects.btsettings4;
    s_buttons[4] = objects.btsettings5;
    s_buttons[5] = objects.btsettings6;
    s_buttons[6] = objects.btsettings7;
    s_buttons[7] = objects.btsettings8;

    s_labels[0] = objects.lbsettings1;
    s_labels[1] = objects.lbsettings2;
    s_labels[2] = objects.lbsettings3;
    s_labels[3] = objects.lbsettings4;
    s_labels[4] = objects.lbsettings5;
    s_labels[5] = objects.lbsettings6;
    s_labels[6] = objects.lbsettings7;
    s_labels[7] = objects.lbsettings8;

    s_title_label = objects.lbsettingstitle;
}

static void ParametersMenu_InitOperatingProfileNode(void)
{
    uint8_t i;

    for (i = 0; i < MENU_BUTTON_COUNT; ++i) {
        g_node_parameters_operating_profile.items[i] =
            (menu_item_t)MENU_ITEM_EMPTY();
    }

    /* Demo build: no real profiles to populate — the operating-profile
     * submenu stays empty. Replace this with a static list of text_key entries
     * if you want demo selections. */
    (void)i;
}

static bool SettingsMenu_NodeHasVisibleItems(const menu_node_t *node) {
    uint8_t i;

    if (node == NULL) {
        return false;
    }

    for (i = 0; i < MENU_BUTTON_COUNT; ++i) {
        const menu_item_t *item = &node->items[i];
        if (item->type != SETTINGSMENU_ITEM_EMPTY && item->text_key != NULL) {
            return true;
        }
    }
    return false;
}

static bool SettingsMenu_IsItemSelected(const menu_node_t *node,
                                        const menu_item_t *item) {
    if (node == NULL || item == NULL) {
        return false;
    }

    if (!item->selectable ||
        node->selection_mode == SETTINGSMENU_SELECTION_NONE ||
        node->selection_is_selected == NULL) {
        return false;
    }

    return node->selection_is_selected(item->selection_value);
}

static void SettingsMenu_ApplyButtonSelectionStyle(lv_obj_t *button,
                                                   bool selected) {
    const lv_image_dsc_t *released;
    const lv_image_dsc_t *pressed;
    const lv_image_dsc_t *checked_released;

    if (button == NULL) {
        return;
    }

    if (UiTheme_IsDark()) {
        released = &img_menud;
        pressed = &img_menudp;
        checked_released = &img_menuds;
    } else {
        released = &img_menul;
        pressed = &img_menulp;
        checked_released = &img_menuls;
    }

    lv_imagebutton_set_src(button, LV_IMAGEBUTTON_STATE_RELEASED,
                           NULL, released, NULL);
    lv_imagebutton_set_src(button, LV_IMAGEBUTTON_STATE_PRESSED,
                           NULL, pressed, NULL);
    lv_imagebutton_set_src(button, LV_IMAGEBUTTON_STATE_CHECKED_RELEASED,
                           NULL, checked_released, NULL);
    lv_imagebutton_set_src(button, LV_IMAGEBUTTON_STATE_CHECKED_PRESSED,
                           NULL, pressed, NULL);

    lv_imagebutton_set_state(button,
                             selected ? LV_IMAGEBUTTON_STATE_CHECKED_RELEASED
                                      : LV_IMAGEBUTTON_STATE_RELEASED);
}

static const menu_node_t *SettingsMenu_GetRootNode(void) {
    if (s_active_domain == SETTINGSMENU_DOMAIN_PARAMETERS) {
        return &g_node_parameters_root;
    }

    return &g_node_settings_root;
}

static void SettingsMenu_InvokeOnEnterHook(const menu_node_t *node) {
    if (node == &g_node_display_brightness)    { SettingsMenu_OnEnterDisplayBrightness();   return; }
    if (node == &g_node_date_and_time)         { SettingsMenu_OnEnterDateAndTime();         return; }
    if (node == &g_node_audio_volume)          { SettingsMenu_OnEnterAudioVolume();         return; }
    if (node == &g_node_restricted_access)     { SettingsMenu_OnEnterRestrictedAccess();    return; }
    if (node == &g_node_alarms)                { SettingsMenu_OnEnterAlarmLog();            return; }
    if (node == &g_node_about)                 { SettingsMenu_OnEnterAbout();               return; }
    if (node == &g_node_parameters_blank)      { SettingsMenu_OnEnterBlank();               return; }
    if (node == &g_node_parameters_audio_volume) { ParametersMenu_OnEnterAudioVolume();     return; }
}

void SettingsMenu_SetSidebarSelection(uint8_t which) {
    lv_obj_t *buttons[3];
    uint8_t i;

    buttons[0] = objects.leftsidebar__btn_home;
    buttons[1] = objects.leftsidebar__btn_parameter;
    buttons[2] = objects.leftsidebar__btn_settings;

    /* lv_imagebutton only re-picks its displayed image inside refr_image(),
     * which runs on PRESSED/RELEASED/PRESS_LOST events or via
     * lv_imagebutton_set_state(). Mutating lv_obj state directly with
     * lv_obj_remove_state/add_state leaves the previously-selected button
     * displaying its CHECKED image. Drive the state through
     * lv_imagebutton_set_state so every change forces a refresh. */
    for (i = 0; i < 3U; ++i) {
        if (buttons[i] == NULL) {
            continue;
        }
        lv_imagebutton_state_t target = (i == which)
            ? LV_IMAGEBUTTON_STATE_CHECKED_RELEASED
            : LV_IMAGEBUTTON_STATE_RELEASED;
        lv_imagebutton_set_state(buttons[i], target);
    }
}

static void SettingsMenu_SelectHomeSidebar(void) {
    SettingsMenu_SetSidebarSelection(0U);
}

static void SettingsMenu_EnsureInitialized(void) {
    if (!s_initialized) {
        SettingsMenu_Init();
    }
}

void SettingsMenu_Init(void) {
    SettingsMenu_BindObjects();
    ParametersMenu_InitOperatingProfileNode();
    s_active_domain = SETTINGSMENU_DOMAIN_SETTINGS;
    s_current_menu = &g_node_settings_root;
    s_initialized = true;
    SettingsMenu_Refresh();
}

void SettingsMenu_OpenRoot(void) {
    SettingsMenu_EnsureInitialized();
    s_active_domain = SETTINGSMENU_DOMAIN_SETTINGS;
    s_current_menu = &g_node_settings_root;
    SettingsMenu_SetSidebarSelection(2U);
    SettingsMenu_Refresh();
}

void ParametersMenu_OpenRoot(void) {
    SettingsMenu_EnsureInitialized();
    s_active_domain = SETTINGSMENU_DOMAIN_PARAMETERS;
    s_current_menu = &g_node_parameters_root;
    SettingsMenu_SetSidebarSelection(1U);
    SettingsMenu_Refresh();
}

void SettingsMenu_EnterRestricted(void) {
    SettingsMenu_EnsureInitialized();
    s_active_domain = SETTINGSMENU_DOMAIN_SETTINGS;
    s_current_menu = &g_node_restricted;
    SettingsMenu_SetSidebarSelection(2U);
    SettingsMenu_Refresh();
}

void SettingsMenu_HandleButton(uint8_t button_index) {
    const menu_item_t *item;
    bool currently_selected;

    SettingsMenu_EnsureInitialized();

    if (button_index >= MENU_BUTTON_COUNT || s_current_menu == NULL) {
        return;
    }

    item = &s_current_menu->items[button_index];

    if (item->type == SETTINGSMENU_ITEM_EMPTY || item->text_key == NULL) {
        return;
    }

    if (item->type == SETTINGSMENU_ITEM_SUBMENU) {
        if (item->submenu != NULL) {
            s_current_menu = item->submenu;
            SettingsMenu_Refresh();
            if (!SettingsMenu_NodeHasVisibleItems(s_current_menu)) {
                SettingsMenu_InvokeOnEnterHook(s_current_menu);
            }
        }
        return;
    }

    currently_selected = SettingsMenu_IsItemSelected(s_current_menu, item);

    if (item->selectable && s_current_menu->selection_activate != NULL) {
        s_current_menu->selection_activate(item->selection_value, currently_selected);
        SettingsMenu_Refresh();

        if (item->action != NULL) {
            item->action();
        }
        return;
    }

    if (item->type == SETTINGSMENU_ITEM_ACTION && item->action != NULL) {
        item->action();
    }
}

void SettingsMenu_Back(void) {
    SettingsMenu_EnsureInitialized();

    if (s_current_menu != NULL && s_current_menu->parent != NULL) {
        s_current_menu = s_current_menu->parent;
        SettingsMenu_Refresh();
        return;
    }

    SettingsMenu_SelectHomeSidebar();
    loadScreen(SCREEN_ID_MAINSCREEN);
}

void SettingsMenu_Refresh(void) {
    uint8_t i;
    const char *title_key;
    const char *title_text;

    if (!s_initialized) {
        return;
    }

    SettingsMenu_BindObjects();

    if (s_current_menu == NULL) {
        s_current_menu = SettingsMenu_GetRootNode();
    }

    if (s_active_domain == SETTINGSMENU_DOMAIN_PARAMETERS) {
        SettingsMenu_SetSidebarSelection(1U);

        /* Parameters tab is a splash takeover in the demo — hide every
         * settings-menu control and put the splash image up. */
        for (i = 0; i < MENU_BUTTON_COUNT; ++i) {
            if (s_buttons[i] != NULL) {
                lv_obj_add_flag(s_buttons[i], LV_OBJ_FLAG_HIDDEN);
            }
            if (s_labels[i] != NULL) {
                lv_label_set_text(s_labels[i], "");
            }
        }
        if (s_title_label != NULL) {
            lv_obj_add_flag(s_title_label, LV_OBJ_FLAG_HIDDEN);
        }
        if (objects.bt_setclose != NULL) {
            lv_obj_add_flag(objects.bt_setclose, LV_OBJ_FLAG_HIDDEN);
        }
        UiParametersSplash_Show();
        return;
    }

    /* Settings domain: ensure splash + parameters takeover are torn down,
     * restore visibility of the menu chrome before the per-item refresh. */
    UiParametersSplash_Hide();
    if (s_title_label != NULL) {
        lv_obj_remove_flag(s_title_label, LV_OBJ_FLAG_HIDDEN);
    }
    if (objects.bt_setclose != NULL) {
        lv_obj_remove_flag(objects.bt_setclose, LV_OBJ_FLAG_HIDDEN);
    }
    SettingsMenu_SetSidebarSelection(2U);

    title_key = SettingsMenu_GetCurrentTitleKey();
    title_text = SETTINGS_MENU_TR(title_key);
    if (s_title_label != NULL) {
        lv_label_set_text(s_title_label, title_text);
    }

    for (i = 0; i < MENU_BUTTON_COUNT; ++i) {
        const menu_item_t *item = &s_current_menu->items[i];
        lv_obj_t *button = s_buttons[i];
        lv_obj_t *label = s_labels[i];
        const char *text;
        bool selected;

        if (item->type == SETTINGSMENU_ITEM_EMPTY || item->text_key == NULL) {
            if (button != NULL) {
                lv_obj_add_flag(button, LV_OBJ_FLAG_HIDDEN);
                SettingsMenu_ApplyButtonSelectionStyle(button, false);
            }
            if (label != NULL) {
                lv_label_set_text(label, "");
            }
            continue;
        }

        text = SETTINGS_MENU_TR(item->text_key);
        selected = SettingsMenu_IsItemSelected(s_current_menu, item);

        if (button != NULL) {
            lv_obj_clear_flag(button, LV_OBJ_FLAG_HIDDEN);
            lv_obj_remove_state(button, LV_STATE_DISABLED);
            SettingsMenu_ApplyButtonSelectionStyle(button, selected);
        }
        if (label != NULL) {
            lv_label_set_text(label, text);
        }
    }
}

const char *SettingsMenu_GetCurrentTitleKey(void) {
    if (s_current_menu != NULL && s_current_menu->title_key != NULL) {
        return s_current_menu->title_key;
    }
    if (s_active_domain == SETTINGSMENU_DOMAIN_PARAMETERS) {
        return "TXT_PARAMETERS";
    }
    return "TXT_SETTINGS";
}

static bool SettingsMenu_IsLanguageSelected(uint32_t selection_value) {
    return (uint32_t)Languages_GetLanguage() == selection_value;
}

static void SettingsMenu_ActivateLanguageSelection(uint32_t selection_value,
                                                   bool currently_selected) {
    if (currently_selected || selection_value >= (uint32_t)UI_LANGUAGE_COUNT) {
        return;
    }

    Languages_SetLanguage((ui_language_t)selection_value);
    AppContext_SetLanguage((uint8_t)selection_value);
    AppAlarm_PushWithValue(APP_ALARM_INFO,
                           "TXT_LOG_LANGUAGE_CHANGED",
                           (int32_t)selection_value);
    AppFeedback_Confirm();
    /* Demo build: no flash persistence — value is in RAM until reboot. */
}

static bool ParametersMenu_IsOperatingProfileSelected(uint32_t selection_value) {
    return (uint32_t)s_demo_profile == selection_value;
}

static void ParametersMenu_ActivateOperatingProfileSelection(uint32_t selection_value,
                                                             bool currently_selected) {
    if (currently_selected) {
        return;
    }

    s_demo_profile = (uint8_t)selection_value;
}

__weak void SettingsMenu_ActionLanguageEnglish(void) {
    Languages_SetLanguage(UI_LANGUAGE_ENGLISH);
    SettingsMenu_Refresh();
}

__weak void SettingsMenu_ActionLanguagePortuguese(void) {
    Languages_SetLanguage(UI_LANGUAGE_PORTUGUESE);
    SettingsMenu_Refresh();
}

__weak void SettingsMenu_ActionLanguageSpanish(void) {
    Languages_SetLanguage(UI_LANGUAGE_SPANISH);
    SettingsMenu_Refresh();
}

__weak void SettingsMenu_ActionLanguageRussian(void) {
    Languages_SetLanguage(UI_LANGUAGE_RUSSIAN);
    SettingsMenu_Refresh();
}

__weak void SettingsMenu_ActionLanguageGerman(void) {
    Languages_SetLanguage(UI_LANGUAGE_GERMAN);
    SettingsMenu_Refresh();
}

__weak void SettingsMenu_OnEnterDisplayBrightness(void) {}
__weak void SettingsMenu_OnEnterDateAndTime(void)       {}
__weak void SettingsMenu_OnEnterAudioVolume(void)       {}
__weak void SettingsMenu_OnEnterRestrictedAccess(void)  {}
__weak void SettingsMenu_OnEnterBlank(void)             {}
__weak void SettingsMenu_OnEnterAbout(void)             {}
__weak void SettingsMenu_OnEnterAlarmLog(void)          {}
__weak void ParametersMenu_OnEnterAudioVolume(void)     {}

void ParametersMenu_LeaveScreen(void) {
    SettingsMenu_LeaveScreen();
}

void ParametersMenu_Tick(void) {
    SettingsMenu_Tick();
}
