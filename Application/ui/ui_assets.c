#include "ui_assets.h"

#include "images.h"
#include "ui_assets_pack.h"

#define UI_ASSET_SELECT(theme, dark_symbol, light_symbol) \
    ((theme) == UI_THEME_LIGHT ? &(light_symbol) : &(dark_symbol))

const lv_image_dsc_t*ui_asset_bg_main(ui_theme_t theme) {
    (void) theme;
    return NULL;
}

const lv_image_dsc_t *ui_asset_status_green(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_status_green_normal, ui_img_light_status_green_normal);
}

const lv_image_dsc_t *ui_asset_status_yellow(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_status_yellow_warning, ui_img_light_status_yellow_warning);
}

const lv_image_dsc_t *ui_asset_status_red(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_status_red_error, ui_img_light_status_red_error);
}

const lv_image_dsc_t *ui_asset_status_blue(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_status_blue_idle, ui_img_light_status_blue_idle);
}

const lv_image_dsc_t *ui_asset_status_gray(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_status_gray_disabled, ui_img_light_status_gray_disabled);
}

const lv_image_dsc_t *ui_asset_progress_track(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_progress_track, ui_img_light_progress_track);
}

const lv_image_dsc_t *ui_asset_progress_fill_normal(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_progress_fill_normal, ui_img_light_progress_fill_normal);
}

const lv_image_dsc_t *ui_asset_progress_fill_warning(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_progress_fill_warning, ui_img_light_progress_fill_warning);
}

const lv_image_dsc_t *ui_asset_progress_fill_error(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_progress_fill_error, ui_img_light_progress_fill_error);
}

const lv_image_dsc_t *ui_asset_progress_fill_disabled(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_progress_fill_disabled, ui_img_light_progress_fill_disabled);
}

const lv_image_dsc_t *ui_asset_arc_track(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_arc_track, ui_img_light_arc_track);
}

const lv_image_dsc_t *ui_asset_arc_fill_normal(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_arc_fill_normal, ui_img_light_arc_fill_normal);
}

const lv_image_dsc_t *ui_asset_arc_fill_warning(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_arc_fill_warning, ui_img_light_arc_fill_warning);
}

const lv_image_dsc_t *ui_asset_arc_fill_error(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_arc_fill_error, ui_img_light_arc_fill_error);
}

const lv_image_dsc_t *ui_asset_arc_fill_disabled(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_arc_fill_disabled, ui_img_light_arc_fill_disabled);
}

const lv_image_dsc_t *ui_asset_btn_plus_released(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_btn_plus_released, ui_img_light_btn_plus_released);
}

const lv_image_dsc_t *ui_asset_btn_plus_pressed(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_btn_plus_pressed, ui_img_light_btn_plus_pressed);
}

const lv_image_dsc_t *ui_asset_btn_plus_disabled(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_btn_plus_disabled, ui_img_light_btn_plus_disabled);
}

const lv_image_dsc_t *ui_asset_btn_minus_released(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_btn_minus_released, ui_img_light_btn_minus_released);
}

const lv_image_dsc_t *ui_asset_btn_minus_pressed(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_btn_minus_pressed, ui_img_light_btn_minus_pressed);
}

const lv_image_dsc_t *ui_asset_btn_minus_disabled(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_btn_minus_disabled, ui_img_light_btn_minus_disabled);
}

const lv_image_dsc_t *ui_asset_btn_action_start_released(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_btn_action_start_released, ui_img_light_btn_action_start_released);
}

const lv_image_dsc_t *ui_asset_btn_action_start_pressed(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_btn_action_start_pressed, ui_img_light_btn_action_start_pressed);
}

const lv_image_dsc_t *ui_asset_btn_action_stop_released(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_btn_action_stop_released, ui_img_light_btn_action_stop_released);
}

const lv_image_dsc_t *ui_asset_btn_action_stop_pressed(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_btn_action_stop_pressed, ui_img_light_btn_action_stop_pressed);
}

const lv_image_dsc_t *ui_asset_btn_action_disabled(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_btn_action_disabled, ui_img_light_btn_action_disabled);
}

const lv_image_dsc_t *ui_asset_menu_box_released(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_menu_box_released, ui_img_light_menu_box_released);
}

const lv_image_dsc_t *ui_asset_menu_box_pressed(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_menu_box_pressed, ui_img_light_menu_box_pressed);
}

const lv_image_dsc_t *ui_asset_menu_box_selected(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_menu_box_selected, ui_img_light_menu_box_selected);
}

const lv_image_dsc_t *ui_asset_menu_box_disabled(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_menu_box_disabled, ui_img_light_menu_box_disabled);
}

const lv_image_dsc_t *ui_asset_sidebar_main_released(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_sidebar_main_released, ui_img_light_sidebar_main_released);
}

const lv_image_dsc_t *ui_asset_sidebar_main_pressed(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_sidebar_main_pressed, ui_img_light_sidebar_main_pressed);
}

const lv_image_dsc_t *ui_asset_sidebar_main_selected(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_sidebar_main_selected, ui_img_light_sidebar_main_selected);
}

const lv_image_dsc_t *ui_asset_sidebar_main_disabled(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_sidebar_main_disabled, ui_img_light_sidebar_main_disabled);
}

const lv_image_dsc_t *ui_asset_sidebar_settings_released(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_sidebar_settings_released, ui_img_light_sidebar_settings_released);
}

const lv_image_dsc_t *ui_asset_sidebar_settings_pressed(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_sidebar_settings_pressed, ui_img_light_sidebar_settings_pressed);
}

const lv_image_dsc_t *ui_asset_sidebar_settings_selected(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_sidebar_settings_selected, ui_img_light_sidebar_settings_selected);
}

const lv_image_dsc_t *ui_asset_sidebar_settings_disabled(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_sidebar_settings_disabled, ui_img_light_sidebar_settings_disabled);
}

const lv_image_dsc_t *ui_asset_sidebar_info_released(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_sidebar_info_released, ui_img_light_sidebar_info_released);
}

const lv_image_dsc_t *ui_asset_sidebar_info_pressed(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_sidebar_info_pressed, ui_img_light_sidebar_info_pressed);
}

const lv_image_dsc_t *ui_asset_sidebar_info_selected(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_sidebar_info_selected, ui_img_light_sidebar_info_selected);
}

const lv_image_dsc_t *ui_asset_sidebar_info_disabled(ui_theme_t theme) {
    return UI_ASSET_SELECT(theme, ui_img_dark_sidebar_info_disabled, ui_img_light_sidebar_info_disabled);
}
