/**
 * @file  ui_theme.c
 * @brief See ui_theme.h.
 */
#include "ui_theme.h"

#include "images.h"
#include "lvgl/lvgl.h"
#include "screens.h"
#include "settingsmenu.h"

/* Background colours per theme. */
#define THEME_BG_LIGHT          0xECECECu
#define THEME_BG_DARK           0x161616u
#define THEME_BG_DARK_WIDGET    0x000000u   /* widgetscreen keeps pure black in dark */

/* Strong-emphasis label colour (was 0xffffff in the EEZ export). */
#define THEME_TEXT_STRONG_LIGHT 0x000000u
#define THEME_TEXT_STRONG_DARK  0xFFFFFFu

/* Muted label colour (was 0xbebebe in the EEZ export — numeric invert is 0x414141). */
#define THEME_TEXT_MUTED_LIGHT  0x414141u
#define THEME_TEXT_MUTED_DARK   0xBEBEBEu

/* Slider colours. */
#define THEME_SLIDER_TRACK_DARK      0x2C2C2Cu
#define THEME_SLIDER_TRACK_LIGHT     0xD0D0D0u
#define THEME_SLIDER_INDICATOR_DARK  0xFFFFFFu
#define THEME_SLIDER_INDICATOR_LIGHT 0x2C2C2Cu

static bool s_dark;

/* Forward-declared external hook implemented by ui_brightness.c: lets the
 * active brightness/volume slider hosts re-apply theme colours mid-session. */
extern void UiBrightness_OnThemeChange(bool dark);

/* Forward-declared external hook implemented by ui_topbar_clock.c: recolours
 * the persistent layer_top clock label. */
extern void UiTopbarClock_OnThemeChange(bool dark);

typedef struct {
    const lv_image_dsc_t *released;
    const lv_image_dsc_t *pressed;
    const lv_image_dsc_t *checked_released;
    const lv_image_dsc_t *checked_pressed;
} theme_imgset_t;

static const theme_imgset_t k_home_dark      = { &img_homed,     &img_homedp,     &img_homeds,     &img_homedp     };
static const theme_imgset_t k_home_light     = { &img_homel,     &img_homelp,     &img_homels,     &img_homelp     };
static const theme_imgset_t k_info_dark      = { &img_infod,     &img_infodp,     &img_infods,     &img_infodp     };
static const theme_imgset_t k_info_light     = { &img_infol,     &img_infolp,     &img_infols,     &img_infolp     };
static const theme_imgset_t k_settings_dark  = { &img_settingsd, &img_settingsdp, &img_settingsds, &img_settingsdp };
static const theme_imgset_t k_settings_light = { &img_settingsl, &img_settingslp, &img_settingsls, &img_settingslp };

static void apply_imgset(lv_obj_t *btn, const theme_imgset_t *s) {
    if (btn == NULL) return;
    /* lv_imagebutton_set_src triggers refr_image, so the displayed image
     * re-resolves immediately against the obj's current state (e.g. the
     * currently-selected sidebar button keeps its CHECKED look). */
    lv_imagebutton_set_src(btn, LV_IMAGEBUTTON_STATE_RELEASED,         NULL, s->released,         NULL);
    lv_imagebutton_set_src(btn, LV_IMAGEBUTTON_STATE_PRESSED,          NULL, s->pressed,          NULL);
    lv_imagebutton_set_src(btn, LV_IMAGEBUTTON_STATE_CHECKED_RELEASED, NULL, s->checked_released, NULL);
    lv_imagebutton_set_src(btn, LV_IMAGEBUTTON_STATE_CHECKED_PRESSED,  NULL, s->checked_pressed,  NULL);
}

static void apply_plus_minus(lv_obj_t *btn,
                             const lv_image_dsc_t *released,
                             const lv_image_dsc_t *pressed) {
    if (btn == NULL) return;
    lv_imagebutton_set_src(btn, LV_IMAGEBUTTON_STATE_RELEASED, NULL, released, NULL);
    lv_imagebutton_set_src(btn, LV_IMAGEBUTTON_STATE_PRESSED,  NULL, pressed,  NULL);
}

static void set_bg(lv_obj_t *o, uint32_t hex) {
    if (o == NULL) return;
    lv_obj_set_style_bg_color(o, lv_color_hex(hex), LV_PART_MAIN | LV_STATE_DEFAULT);
}

static void set_text(lv_obj_t *o, uint32_t hex) {
    if (o == NULL) return;
    lv_obj_set_style_text_color(o, lv_color_hex(hex), LV_PART_MAIN | LV_STATE_DEFAULT);
}

/* img_btwide / img_btwidepress / img_btcross have no light/dark artwork pair.
 * Image recolour blends a flat colour into the rendered image — white at high
 * opacity fades the dark base toward light grey, so the button reads well on
 * the #ECECEC light background. In dark mode opa=0 restores the original. */
static void set_recolor(lv_obj_t *o, bool dark) {
    if (o == NULL) return;
    if (dark) {
        lv_obj_set_style_image_recolor_opa(o, 0,   LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_image_recolor_opa(o, 0,   LV_PART_MAIN | LV_STATE_PRESSED);
    } else {
        lv_obj_set_style_image_recolor(o, lv_color_hex(0xFFFFFF),
                                       LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_image_recolor_opa(o, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_image_recolor(o, lv_color_hex(0xFFFFFF),
                                       LV_PART_MAIN | LV_STATE_PRESSED);
        lv_obj_set_style_image_recolor_opa(o, 200, LV_PART_MAIN | LV_STATE_PRESSED);
    }
}

bool UiTheme_IsDark(void) {
    return s_dark;
}

void UiTheme_StyleSlider(lv_obj_t *slider) {
    if (slider == NULL) return;
    uint32_t track     = s_dark ? THEME_SLIDER_TRACK_DARK     : THEME_SLIDER_TRACK_LIGHT;
    uint32_t indicator = s_dark ? THEME_SLIDER_INDICATOR_DARK : THEME_SLIDER_INDICATOR_LIGHT;
    lv_obj_set_style_bg_color(slider, lv_color_hex(track),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(slider, lv_color_hex(indicator),
                              LV_PART_INDICATOR | LV_STATE_DEFAULT);
}

void UiTheme_StyleSliderholder(lv_obj_t *image) {
    if (image == NULL) return;
    lv_image_set_src(image, s_dark ? &img_sliderholderd : &img_sliderholderl);
}

void UiTheme_StyleSliderPlusMinusButton(lv_obj_t *btn, bool is_plus) {
    if (btn == NULL) return;
    const lv_image_dsc_t *released;
    const lv_image_dsc_t *pressed;
    if (is_plus) {
        released = s_dark ? &img_btnplusd  : &img_btplusl;
        pressed  = s_dark ? &img_btnplusdp : &img_btpluslp;
    } else {
        released = s_dark ? &img_btnminusd  : &img_btminusl;
        pressed  = s_dark ? &img_btnminusdp : &img_btminuslp;
    }
    lv_imagebutton_set_src(btn, LV_IMAGEBUTTON_STATE_RELEASED, NULL, released, NULL);
    lv_imagebutton_set_src(btn, LV_IMAGEBUTTON_STATE_PRESSED,  NULL, pressed,  NULL);

    /* EEZ exports the wgslider +/- with a 180° flip + offset pivot on
     * STATE_PRESSED. That makes the icon spin/translate when held — undo it
     * here so the press is silent. Safe to call on dynamic-host buttons too
     * (they have no PRESSED transform set, so this is a no-op there). */
    lv_obj_set_style_transform_rotation(btn, 0, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_transform_pivot_x  (btn, 0, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_transform_pivot_y  (btn, 0, LV_PART_MAIN | LV_STATE_PRESSED);
}

void UiTheme_Apply(bool dark) {
    s_dark = dark;

    /* --- Screen backgrounds ----------------------------------------------- */
    uint32_t bg = dark ? THEME_BG_DARK : THEME_BG_LIGHT;
    set_bg(objects.mainscreen,    bg);
    set_bg(objects.commonscreen,  bg);
    set_bg(objects.settingscreen, bg);
    set_bg(objects.widgetscreen,  dark ? THEME_BG_DARK_WIDGET : THEME_BG_LIGHT);
    if (objects.mainscreen != NULL) {
        lv_obj_set_style_bg_image_src(objects.mainscreen,
                                      &img_bgd,
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (!dark) {
            lv_obj_set_style_bg_image_recolor_opa(objects.mainscreen, 0,
                                                  LV_PART_MAIN | LV_STATE_DEFAULT);
        } else {
            lv_obj_set_style_bg_image_recolor(objects.mainscreen,
                                              lv_color_hex(0x000000),
                                              LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_image_recolor_opa(objects.mainscreen, 170,
                                                  LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }

    /* --- Strong-emphasis labels (originally white) ------------------------ */
    uint32_t strong = dark ? THEME_TEXT_STRONG_DARK : THEME_TEXT_STRONG_LIGHT;
    set_text(objects.txt_setpoint, strong);
    set_text(objects.txt_temperature,    strong);
    set_text(objects.temperature_actual, strong);
    set_text(objects.temperature_set,    strong);
    set_text(objects.txt_messagebox,  strong);
    set_text(objects.lbtoptext,       strong);
    set_text(objects.lbbottext,       strong);

    /* --- Muted labels (originally 0xbebebe) ------------------------------- */
    uint32_t muted = dark ? THEME_TEXT_MUTED_DARK : THEME_TEXT_MUTED_LIGHT;
    set_text(objects.lbsettings1,     muted);
    set_text(objects.lbsettings2,     muted);
    set_text(objects.lbsettings3,     muted);
    set_text(objects.lbsettings4,     muted);
    set_text(objects.lbsettings5,     muted);
    set_text(objects.lbsettings6,     muted);
    set_text(objects.lbsettings7,     muted);
    set_text(objects.lbsettings8,     muted);
    set_text(objects.lbsettingstitle, muted);

    /* --- Sidebar nav buttons --------------------------------------------- */
    apply_imgset(objects.leftsidebar__btn_home,      dark ? &k_home_dark     : &k_home_light);
    apply_imgset(objects.leftsidebar__btn_parameter, dark ? &k_info_dark     : &k_info_light);
    apply_imgset(objects.leftsidebar__btn_settings,  dark ? &k_settings_dark : &k_settings_light);

    /* --- Temperature +/- on mainscreen ----------------------------------- */
    apply_plus_minus(objects.set_temperature_minus,
                     dark ? &img_btnminusd  : &img_btminusl,
                     dark ? &img_btnminusdp : &img_btminuslp);
    apply_plus_minus(objects.set_temperature_plus,
                     dark ? &img_btnplusd   : &img_btplusl,
                     dark ? &img_btnplusdp  : &img_btpluslp);

    /* --- Slider widget +/- (EEZ export uses the same image for R and P) -- */
    apply_plus_minus(objects.wgslider__setsliderminus,
                     dark ? &img_btnminusd : &img_btminusl,
                     dark ? &img_btnminusd : &img_btminusl);
    apply_plus_minus(objects.wgslider__setsliderplus,
                     dark ? &img_btnplusd  : &img_btplusl,
                     dark ? &img_btnplusd  : &img_btplusl);

    /* --- Settings-menu close X ----------------------------------------- */
    set_recolor(objects.bt_setclose, dark);

    /* --- Slider track on wgslider widget -------------------------------- */
    UiTheme_StyleSlider(objects.wgslider__sliderobj);

    /* The wgslider's sliderholder is an unnamed lv_image child of the
     * slider object (created in screens.c). Find it and swap its source. */
    if (objects.wgslider__sliderobj != NULL) {
        uint32_t n = lv_obj_get_child_count(objects.wgslider__sliderobj);
        for (uint32_t i = 0U; i < n; ++i) {
            lv_obj_t *child = lv_obj_get_child(objects.wgslider__sliderobj, (int32_t)i);
            if (lv_obj_check_type(child, &lv_image_class)) {
                UiTheme_StyleSliderholder(child);
                break;
            }
        }
    }

    /* --- Date/time editor widgets (calendar + 3 rollers) ---------------- *
     *
     * Calendar: invert main bg + text; muted day-name strip too.
     * Rollers: invert main bg + text; selected row uses inverse colours. */
    {
        uint32_t cal_bg   = dark ? 0x1F1F1Fu : 0xF5F5F5u;
        uint32_t cal_text = dark ? 0xFFFFFFu : 0x000000u;
        if (objects.datetime__wgcalendar != NULL) {
            lv_obj_set_style_bg_color(objects.datetime__wgcalendar,
                                      lv_color_hex(cal_bg),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(objects.datetime__wgcalendar,
                                        lv_color_hex(cal_text),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(objects.datetime__wgcalendar,
                                      lv_color_hex(cal_bg),
                                      LV_PART_ITEMS | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(objects.datetime__wgcalendar,
                                        lv_color_hex(cal_text),
                                        LV_PART_ITEMS | LV_STATE_DEFAULT);
        }

        /* The 3 rollers live as children 1,2,3 of objects.datetime (calendar
         * is child 0). Only the hour roller is exposed via the objects struct
         * (datetime__obj12), so iterate. */
        if (objects.datetime != NULL) {
            uint32_t n = lv_obj_get_child_count(objects.datetime);
            for (uint32_t i = 0U; i < n; ++i) {
                lv_obj_t *child = lv_obj_get_child(objects.datetime, (int32_t)i);
                if (lv_obj_check_type(child, &lv_roller_class)) {
                    lv_obj_set_style_bg_color(child, lv_color_hex(cal_bg),
                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(child, lv_color_hex(cal_text),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(child, lv_color_hex(cal_text),
                                              LV_PART_SELECTED | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(child, lv_color_hex(cal_bg),
                                                LV_PART_SELECTED | LV_STATE_DEFAULT);
                }
            }
        }
    }

    /* --- Detail-panel sliders that may be live right now (brightness,
     *     volume). ui_brightness.c owns those hosts and re-styles them. -- */
    UiBrightness_OnThemeChange(dark);

    /* Re-apply theme-specific menu button assets if the settings menu is live. */
    SettingsMenu_Refresh();

    /* --- Persistent layer_top clock --------------------------------------- */
    UiTopbarClock_OnThemeChange(dark);
}

static void modeselect_changed_cb(lv_event_t *e) {
    lv_obj_t *sw = lv_event_get_target_obj(e);
    UiTheme_Apply(lv_obj_has_state(sw, LV_STATE_CHECKED));
}

void UiTheme_Init(void) {
    UiTheme_Apply(false);

    if (objects.leftsidebar__modeselect != NULL) {
        lv_obj_remove_state(objects.leftsidebar__modeselect, LV_STATE_CHECKED);
        lv_obj_add_event_cb(objects.leftsidebar__modeselect,
                            modeselect_changed_cb,
                            LV_EVENT_VALUE_CHANGED, NULL);
    }
}
