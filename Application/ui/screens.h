#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl/lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// Screens

enum ScreensEnum {
    _SCREEN_ID_FIRST = 1,
    SCREEN_ID_MAINSCREEN = 1,
    SCREEN_ID_COMMONSCREEN = 2,
    SCREEN_ID_SETTINGSCREEN = 3,
    SCREEN_ID_WIDGETSCREEN = 4,
    SCREEN_ID_OVERLAYSCREEN = 5,
    _SCREEN_ID_LAST = 5
};

typedef struct _objects_t {
    lv_obj_t *mainscreen;
    lv_obj_t *commonscreen;
    lv_obj_t *settingscreen;
    lv_obj_t *widgetscreen;
    lv_obj_t *overlayscreen;
    lv_obj_t *txt_setpoint;
    lv_obj_t *txt_temperature;
    lv_obj_t *temperature_actual;
    lv_obj_t *temperature_set;
    lv_obj_t *set_temperature_minus;
    lv_obj_t *set_temperature_plus;
    lv_obj_t *btn_start_stop;
    lv_obj_t *txt_messagebox;
    lv_obj_t *ledstatus;
    lv_obj_t *leftsidebar;
    lv_obj_t *leftsidebar__btn_home;
    lv_obj_t *leftsidebar__btn_parameter;
    lv_obj_t *leftsidebar__btn_settings;
    lv_obj_t *leftsidebar__modeselect;
    lv_obj_t *lbbottext;
    lv_obj_t *lbtoptext;
    lv_obj_t *btsettings1;
    lv_obj_t *lbsettings1;
    lv_obj_t *btsettings2;
    lv_obj_t *lbsettings2;
    lv_obj_t *btsettings3;
    lv_obj_t *lbsettings3;
    lv_obj_t *btsettings4;
    lv_obj_t *lbsettings4;
    lv_obj_t *btsettings5;
    lv_obj_t *lbsettings5;
    lv_obj_t *btsettings6;
    lv_obj_t *lbsettings6;
    lv_obj_t *btsettings7;
    lv_obj_t *lbsettings7;
    lv_obj_t *btsettings8;
    lv_obj_t *lbsettings8;
    lv_obj_t *lbsettingstitle;
    lv_obj_t *bt_setclose;
    lv_obj_t *wgslider;
    lv_obj_t *wgslider__sliderobj;
    lv_obj_t *wgslider__setsliderminus;
    lv_obj_t *wgslider__setsliderplus;
    lv_obj_t *numpad;
    lv_obj_t *numpad__key1;
    lv_obj_t *numpad__obj0;
    lv_obj_t *numpad__key2;
    lv_obj_t *numpad__obj1;
    lv_obj_t *numpad__key3;
    lv_obj_t *numpad__obj2;
    lv_obj_t *numpad__key4;
    lv_obj_t *numpad__obj3;
    lv_obj_t *numpad__key5;
    lv_obj_t *numpad__obj4;
    lv_obj_t *numpad__key6;
    lv_obj_t *numpad__obj5;
    lv_obj_t *numpad__key7;
    lv_obj_t *numpad__obj6;
    lv_obj_t *numpad__key8;
    lv_obj_t *numpad__obj7;
    lv_obj_t *numpad__key9;
    lv_obj_t *numpad__obj8;
    lv_obj_t *numpad__key0;
    lv_obj_t *numpad__obj9;
    lv_obj_t *numpad__keydel;
    lv_obj_t *numpad__obj10;
    lv_obj_t *numpad__keyok;
    lv_obj_t *numpad__obj11;
    lv_obj_t *numpad__keypadinput;
    lv_obj_t *datetime;
    lv_obj_t *datetime__wgcalendar;
    lv_obj_t *datetime__obj12;
} objects_t;

extern objects_t objects;

void create_screen_mainscreen();
void delete_screen_mainscreen();
void tick_screen_mainscreen();

void create_screen_commonscreen();
void delete_screen_commonscreen();
void tick_screen_commonscreen();

void create_screen_settingscreen();
void delete_screen_settingscreen();
void tick_screen_settingscreen();

void create_screen_widgetscreen();
void delete_screen_widgetscreen();
void tick_screen_widgetscreen();

void create_screen_overlayscreen();
void delete_screen_overlayscreen();
void tick_screen_overlayscreen();

void create_user_widget_leftsidebar(lv_obj_t *parent_obj, int startWidgetIndex);
void tick_user_widget_leftsidebar(int startWidgetIndex);

void create_user_widget_numpad(lv_obj_t *parent_obj, int startWidgetIndex);
void tick_user_widget_numpad(int startWidgetIndex);

void create_user_widget_wgslider(lv_obj_t *parent_obj, int startWidgetIndex);
void tick_user_widget_wgslider(int startWidgetIndex);

void create_user_widget_datetime(lv_obj_t *parent_obj, int startWidgetIndex);
void tick_user_widget_datetime(int startWidgetIndex);

void create_screen_by_id(enum ScreensEnum screenId);
void delete_screen_by_id(enum ScreensEnum screenId);
void tick_screen_by_id(enum ScreensEnum screenId);
void tick_screen(int screen_index);

void create_screens();

// Groups

typedef struct _groups_t {
    lv_group_t *test;
} groups_t;

extern groups_t groups;

void ui_create_groups();

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/