/**
 * @file  ui_about.c
 * @brief Implementation of SettingsMenu_OnEnterAbout — overrides the weak
 *        no-op declared in settingsmenu.c.
 *
 * Renders a small information card on the existing settingscreen when the
 * user navigates Settings → About. Uses the same lifecycle pattern as
 * ui_brightness.c: create on enter, destroy on leave. Cleanup is driven from
 * ui_brightness.c::SettingsMenu_LeaveScreen, which calls UiAbout_LeaveScreen()
 * — declared here in the header-less form (extern in settingsmenu.h would
 * couple the two, so we use a private extern instead).
 */

#include "fonts.h"
#include "languages.h"
#include "lvgl/lvgl.h"
#include "screens.h"
#include "settingsmenu.h"

#include <stdbool.h>

#define ABOUT_X      196
#define ABOUT_Y      170
#define ABOUT_W      560
#define ABOUT_H      280

static lv_obj_t *s_container;
static lv_obj_t *s_title;
static lv_obj_t *s_body;
static bool      s_active;

static lv_obj_t *make_label(lv_obj_t *parent,
                            lv_coord_t y,
                            const lv_font_t *font,
                            uint32_t color,
                            const char *text) {
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_pos(l, 16, y);
    lv_obj_set_size(l, ABOUT_W - 32, LV_SIZE_CONTENT);
    lv_obj_set_style_text_font(l, font, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(l, lv_color_hex(color),
                                LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_label_set_text(l, text);
    return l;
}

void SettingsMenu_OnEnterAbout(void) {
    if (objects.settingscreen == NULL || s_active) {
        return;
    }

    s_container = lv_obj_create(objects.settingscreen);
    lv_obj_set_pos(s_container, ABOUT_X, ABOUT_Y);
    lv_obj_set_size(s_container, ABOUT_W, ABOUT_H);
    lv_obj_set_style_bg_color(s_container, lv_color_hex(0x202020),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(s_container, lv_color_hex(0x404040),
                                  LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(s_container, 1,
                                  LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(s_container, 8,
                            LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_remove_flag(s_container, LV_OBJ_FLAG_SCROLLABLE);

    s_title = make_label(s_container, 16,
                         &ui_font_source_sans_sb_30, 0xFFFFFF,
                         Languages_Translate("TXT_ABOUT_TITLE"));

    s_body = make_label(s_container, 64,
                        &ui_font_source_sans_sb_20, 0xBEBEBE,
                        "LVGL + EEZ Studio + AI\n"
                        "Target: STM32U5G9J-DK2\n"
                        "Display: 7\" capacitive touch, 800x480\n"
                        "Simulator: EEZ Studio Docker\n"
                        "\n"
                        "AI-generated code must be reviewed\n"
                        "before use in a final product.");

    s_active = true;
}

void UiAbout_LeaveScreen(void) {
    if (!s_active) {
        return;
    }
    if (s_container != NULL) {
        lv_obj_delete(s_container);
    }
    s_container = NULL;
    s_title     = NULL;
    s_body      = NULL;
    s_active    = false;
}
