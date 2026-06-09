/**
 * @file  ui_theme.h
 * @brief Light/dark theme controller driven by the leftsidebar modeselect switch.
 *
 * Default theme is LIGHT (modeselect off). Flipping the switch to ON applies
 * DARK. The controller swaps the imagebutton assets that ship with `_d` (dark)
 * and `_l` (light) variants, inverts label text colours, and repaints screen
 * backgrounds. UiTheme_Init() must run after ui_init() so the EEZ-created
 * objects exist.
 */
#ifndef APPLICATION_UI_UI_THEME_H
#define APPLICATION_UI_UI_THEME_H

#include <stdbool.h>

#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

void UiTheme_Init(void);
void UiTheme_Apply(bool dark);
bool UiTheme_IsDark(void);

/* Apply current theme to a slider (track bg, indicator colour, borders).
 * Use from anywhere that builds a slider, so the colours match the active
 * theme at construction time. */
void UiTheme_StyleSlider(lv_obj_t *slider);

/* Apply current theme to an imagebutton serving as a slider +/- button.
 * `is_plus` selects the plus or minus artwork. */
void UiTheme_StyleSliderPlusMinusButton(lv_obj_t *btn, bool is_plus);

/* Swap the lv_image's src between img_sliderholderd / img_sliderholderl per
 * the active theme. */
void UiTheme_StyleSliderholder(lv_obj_t *image);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_UI_UI_THEME_H */
