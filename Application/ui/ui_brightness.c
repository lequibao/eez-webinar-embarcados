/**
 * @file  ui_brightness.c
 * @brief Brightness + audio-volume slider widgets for the settings menu.
 *
 * Wires two menu items to live LVGL slider widgets:
 *   - Settings → Display Brightness   → drives BspLed_SetBacklight
 *   - Parameters → Audio Volume       → drives SvcAudio_SetSongVolumePct
 *
 * Sliders are created on the settings screen when the user enters the
 * matching menu item, and destroyed when the screen is left. The values
 * live in RAM only (no flash persistence in the demo).
 */

#include "settingsmenu.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "app_audio_feedback.h"
#include "fonts.h"
#include "languages.h"
#include "lvgl/lvgl.h"
#include "screens.h"
#include "ui_hw_compat.h"
#include "ui_theme.h"

/* ---- Configuration --------------------------------------------------- */
#define DEMO_BRIGHTNESS_MIN_PCT     20U
#define DEMO_BRIGHTNESS_MAX_PCT     100U
#define DEMO_BRIGHTNESS_STEP_PCT    5U
#define DEMO_BRIGHTNESS_DEFAULT     80U

#define DEMO_VOLUME_MIN_PCT         0U
#define DEMO_VOLUME_MAX_PCT         100U
#define DEMO_VOLUME_STEP_PCT        5U

#define SLIDER_X                    196
#define SLIDER_BRIGHTNESS_LABEL_Y   180
#define SLIDER_BRIGHTNESS_Y         205
#define SLIDER_VOLUME_LABEL_Y       290
#define SLIDER_VOLUME_Y             315

/* ---- Backing state --------------------------------------------------- */
static uint8_t s_brightness_pct = DEMO_BRIGHTNESS_DEFAULT;

static UiSliderHost s_brightness_host;
static UiSliderHost s_volume_host;
static lv_obj_t    *s_brightness_label = NULL;
static lv_obj_t    *s_volume_label     = NULL;

typedef enum {
    DETAIL_NONE = 0,
    DETAIL_BRIGHTNESS,
    DETAIL_VOLUME,
} active_detail_t;

static active_detail_t s_active = DETAIL_NONE;

/* ---- Helpers --------------------------------------------------------- */
static uint8_t clamp_brightness(uint8_t v) {
    if (v < DEMO_BRIGHTNESS_MIN_PCT) return DEMO_BRIGHTNESS_MIN_PCT;
    if (v > DEMO_BRIGHTNESS_MAX_PCT) return DEMO_BRIGHTNESS_MAX_PCT;
    return v;
}

static uint8_t clamp_volume(uint8_t v) {
    if (v > DEMO_VOLUME_MAX_PCT) return DEMO_VOLUME_MAX_PCT;
    return v;
}

static int32_t brightness_slider_get(void *ctx) {
    (void)ctx;
    return (int32_t)s_brightness_pct;
}

static void brightness_slider_set(int32_t value, void *ctx) {
    (void)ctx;
    SettingsMenu_ApplyBrightnessPercent((uint8_t)value);
}

static int32_t volume_slider_get(void *ctx) {
    (void)ctx;
    return (int32_t)SvcAudio_GetSongVolumePct();
}

static void volume_slider_set(int32_t value, void *ctx) {
    (void)ctx;
    uint8_t before = SvcAudio_GetSongVolumePct();
    uint8_t after  = clamp_volume((uint8_t)value);
    SvcAudio_SetSongVolumePct(after);
    UiSliderHost_Sync(&s_volume_host);
    /* Audible confirmation each time the value actually changes. Skipping
     * no-op writes keeps the slider drag from becoming a continuous beep
     * stream while the user holds at the same step. */
    if (after != before) {
        AppFeedback_Confirm();
    }
}

static lv_obj_t *create_slider_label(lv_coord_t y, const char *text_key) {
    if (objects.settingscreen == NULL) {
        return NULL;
    }
    lv_obj_t *label = lv_label_create(objects.settingscreen);
    lv_obj_set_pos(label, SLIDER_X, y);
    lv_obj_set_size(label, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_text_font(label, &ui_font_source_sans_sb_20,
                               LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(label, lv_color_hex(0xbebebe),
                                LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(label, Languages_Translate(text_key));
    return label;
}

static void show_brightness_widget(void) {
    if (objects.settingscreen == NULL) {
        return;
    }
    if (s_brightness_label == NULL) {
        s_brightness_label = create_slider_label(SLIDER_BRIGHTNESS_LABEL_Y,
                                                 "TXT_DISPLAY_BRIGHTNESS");
    }
    if (s_brightness_host.container == NULL) {
        UiSliderHost_Init(&s_brightness_host,
                          DEMO_BRIGHTNESS_MIN_PCT,
                          DEMO_BRIGHTNESS_MAX_PCT,
                          DEMO_BRIGHTNESS_STEP_PCT,
                          brightness_slider_get,
                          brightness_slider_set,
                          NULL);
        (void)UiSliderHost_Create(&s_brightness_host,
                                  objects.settingscreen,
                                  SLIDER_X,
                                  SLIDER_BRIGHTNESS_Y);
    }
    UiSliderHost_Sync(&s_brightness_host);
    (void)BspLed_SetBacklight(s_brightness_pct, 0U);
}

static void show_volume_widget(void) {
    if (objects.settingscreen == NULL) {
        return;
    }
    if (s_volume_label == NULL) {
        s_volume_label = create_slider_label(SLIDER_VOLUME_LABEL_Y,
                                             "TXT_AUDIO_VOLUME");
    }
    if (s_volume_host.container == NULL) {
        UiSliderHost_Init(&s_volume_host,
                          DEMO_VOLUME_MIN_PCT,
                          DEMO_VOLUME_MAX_PCT,
                          DEMO_VOLUME_STEP_PCT,
                          volume_slider_get,
                          volume_slider_set,
                          NULL);
        (void)UiSliderHost_Create(&s_volume_host,
                                  objects.settingscreen,
                                  SLIDER_X,
                                  SLIDER_VOLUME_Y);
    }
    UiSliderHost_Sync(&s_volume_host);
}

static void destroy_widgets(void) {
    UiSliderHost_Destroy(&s_brightness_host);
    UiSliderHost_Destroy(&s_volume_host);

    if (s_brightness_label != NULL) {
        lv_obj_delete(s_brightness_label);
        s_brightness_label = NULL;
    }
    if (s_volume_label != NULL) {
        lv_obj_delete(s_volume_label);
        s_volume_label = NULL;
    }
}

/* ---- Public brightness API (also called from svc_power_state) ------- */
uint8_t SettingsMenu_GetBrightnessPercent(void) {
    return s_brightness_pct;
}

void SettingsMenu_ApplyBrightnessPercent(uint8_t percent) {
    s_brightness_pct = clamp_brightness(percent);
    (void)BspLed_SetBacklight(s_brightness_pct, 0U);
    if (s_active == DETAIL_BRIGHTNESS) {
        UiSliderHost_Sync(&s_brightness_host);
    }
}

/* ---- SettingsMenu lifecycle hooks ----------------------------------- */
void SettingsMenu_OnEnterDisplayBrightness(void) {
    s_active = DETAIL_BRIGHTNESS;
    show_brightness_widget();
}

/* Audio volume is reachable from BOTH menus — settings root (new) and
 * parameters root (legacy). Both hooks spawn the same widget on the same
 * settingscreen parent, so opening either one looks identical. */
void SettingsMenu_OnEnterAudioVolume(void) {
    s_active = DETAIL_VOLUME;
    show_volume_widget();
}

void ParametersMenu_OnEnterAudioVolume(void) {
    s_active = DETAIL_VOLUME;
    show_volume_widget();
}

void UiBrightness_OnThemeChange(bool dark) {
    (void)dark; /* helpers read the current theme from ui_theme directly */

    /* Slider label colours invert with the rest of the muted-text family. */
    uint32_t muted = UiTheme_IsDark() ? 0xBEBEBEu : 0x414141u;
    if (s_brightness_label != NULL) {
        lv_obj_set_style_text_color(s_brightness_label, lv_color_hex(muted),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    if (s_volume_label != NULL) {
        lv_obj_set_style_text_color(s_volume_label, lv_color_hex(muted),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    if (s_brightness_host.slider != NULL) {
        UiTheme_StyleSlider(s_brightness_host.slider);
        UiTheme_StyleSliderholder(s_brightness_host.sliderholder_image);
        UiTheme_StyleSliderPlusMinusButton(s_brightness_host.minus_button, false);
        UiTheme_StyleSliderPlusMinusButton(s_brightness_host.plus_button,  true);
    }
    if (s_volume_host.slider != NULL) {
        UiTheme_StyleSlider(s_volume_host.slider);
        UiTheme_StyleSliderholder(s_volume_host.sliderholder_image);
        UiTheme_StyleSliderPlusMinusButton(s_volume_host.minus_button, false);
        UiTheme_StyleSliderPlusMinusButton(s_volume_host.plus_button,  true);
    }
}

void SettingsMenu_LeaveScreen(void) {
    /* Tear down every detail panel that might be live. Each callee returns
     * immediately if its own widgets aren't active, so this is cheap. */
    UiAbout_LeaveScreen();
    UiAlarms_LeaveScreen();
    UiDatetime_LeaveScreen();
    UiRestricted_LeaveScreen();

    if (s_active != DETAIL_NONE) {
        destroy_widgets();
        s_active = DETAIL_NONE;
    }
}

void SettingsMenu_Tick(void) {
    /* Keep the slider visuals in sync if something else changes the value. */
    if (s_active == DETAIL_BRIGHTNESS) {
        UiSliderHost_Sync(&s_brightness_host);
    } else if (s_active == DETAIL_VOLUME) {
        UiSliderHost_Sync(&s_volume_host);
    }
    /* Detail panels refresh themselves on a revision/clock tick. */
    UiAlarms_Tick();
    UiDatetime_Tick();
}
