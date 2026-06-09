#ifndef UI_ASSETS_H
#define UI_ASSETS_H

#include <lvgl/lvgl.h>

typedef enum {
    UI_THEME_DARK = 0,
    UI_THEME_LIGHT
} ui_theme_t;

const lv_image_dsc_t *ui_asset_bg_main(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_status_green(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_status_yellow(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_status_red(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_status_blue(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_status_gray(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_progress_track(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_progress_fill_normal(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_progress_fill_warning(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_progress_fill_error(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_progress_fill_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_arc_track(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_arc_fill_normal(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_arc_fill_warning(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_arc_fill_error(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_arc_fill_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_btn_plus_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_plus_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_plus_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_btn_minus_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_minus_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_minus_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_btn_action_start_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_action_start_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_action_stop_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_action_stop_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_action_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_menu_box_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_menu_box_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_menu_box_selected(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_menu_box_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_sidebar_main_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_main_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_main_selected(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_main_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_sidebar_settings_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_settings_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_settings_selected(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_settings_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_sidebar_info_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_info_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_info_selected(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_info_disabled(ui_theme_t theme);

#endif /* UI_ASSETS_H */
