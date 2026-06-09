#ifndef EEZ_LVGL_UI_IMAGES_H
#define EEZ_LVGL_UI_IMAGES_H

#include <lvgl/lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

extern const lv_img_dsc_t img_btnminusd;
extern const lv_img_dsc_t img_btnminusdp;
extern const lv_img_dsc_t img_btminusl;
extern const lv_img_dsc_t img_btminuslp;
extern const lv_img_dsc_t img_btnplusd;
extern const lv_img_dsc_t img_btnplusdp;
extern const lv_img_dsc_t img_btplusl;
extern const lv_img_dsc_t img_btpluslp;
extern const lv_img_dsc_t img_start;
extern const lv_img_dsc_t img_startpress;
extern const lv_img_dsc_t img_stop;
extern const lv_img_dsc_t img_stoppress;
extern const lv_img_dsc_t img_btcross;
extern const lv_img_dsc_t img_btpress;
extern const lv_img_dsc_t img_btidle;
extern const lv_img_dsc_t img_sliderholderd;
extern const lv_img_dsc_t img_splash;
extern const lv_img_dsc_t img_homed;
extern const lv_img_dsc_t img_homedp;
extern const lv_img_dsc_t img_homeds;
extern const lv_img_dsc_t img_homel;
extern const lv_img_dsc_t img_homelp;
extern const lv_img_dsc_t img_homels;
extern const lv_img_dsc_t img_infod;
extern const lv_img_dsc_t img_infodp;
extern const lv_img_dsc_t img_infods;
extern const lv_img_dsc_t img_infol;
extern const lv_img_dsc_t img_infolp;
extern const lv_img_dsc_t img_infols;
extern const lv_img_dsc_t img_settingsd;
extern const lv_img_dsc_t img_settingsdp;
extern const lv_img_dsc_t img_settingsds;
extern const lv_img_dsc_t img_settingsl;
extern const lv_img_dsc_t img_settingslp;
extern const lv_img_dsc_t img_settingsls;
extern const lv_img_dsc_t img_menud;
extern const lv_img_dsc_t img_menudp;
extern const lv_img_dsc_t img_menuds;
extern const lv_img_dsc_t img_menul;
extern const lv_img_dsc_t img_menulp;
extern const lv_img_dsc_t img_menuls;
extern const lv_img_dsc_t img_sliderholderl;
extern const lv_img_dsc_t img_bgd;

#ifndef EXT_IMG_DESC_T
#define EXT_IMG_DESC_T
typedef struct _ext_img_desc_t {
    const char *name;
    const lv_img_dsc_t *img_dsc;
} ext_img_desc_t;
#endif

extern const ext_img_desc_t images[43];

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_IMAGES_H*/