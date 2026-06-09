/**
 * @file  ui_parameters_splash.c
 * @brief See ui_parameters_splash.h.
 */
#include "ui_parameters_splash.h"

#include "images.h"
#include "lvgl/lvgl.h"
#include "screens.h"

/* Settings content area excluding the 96 px-wide leftsidebar overlay. */
#define SPLASH_X         96
#define SPLASH_Y         0
#define SPLASH_W         704
#define SPLASH_H         480

static lv_obj_t *s_splash;

void UiParametersSplash_Show(void) {
    if (objects.settingscreen == NULL) {
        return;
    }

    if (s_splash == NULL) {
        s_splash = lv_image_create(objects.settingscreen);
        lv_image_set_src(s_splash, &img_splash);
        lv_obj_set_pos(s_splash, SPLASH_X, SPLASH_Y);
        lv_obj_set_size(s_splash, SPLASH_W, SPLASH_H);
        /* CONTAIN preserves the splash's aspect ratio and rescales it to the
         * largest size that fits inside the widget's box. */
        lv_image_set_inner_align(s_splash, LV_IMAGE_ALIGN_CONTAIN);
        lv_obj_remove_flag(s_splash,
                           LV_OBJ_FLAG_CLICK_FOCUSABLE |
                           LV_OBJ_FLAG_GESTURE_BUBBLE |
                           LV_OBJ_FLAG_SCROLLABLE |
                           LV_OBJ_FLAG_SCROLL_CHAIN_HOR |
                           LV_OBJ_FLAG_SCROLL_CHAIN_VER);
    } else if (lv_obj_get_parent(s_splash) != objects.settingscreen) {
        lv_obj_set_parent(s_splash, objects.settingscreen);
    }

    lv_obj_remove_flag(s_splash, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_splash);
}

void UiParametersSplash_Hide(void) {
    if (s_splash != NULL) {
        lv_obj_add_flag(s_splash, LV_OBJ_FLAG_HIDDEN);
    }
}
