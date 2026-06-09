#ifndef EEZ_LVGL_UI_EVENTS_H
#define EEZ_LVGL_UI_EVENTS_H

#include <lvgl/lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "screens.h"
#include "vars.h"
extern void action_btn_start_stop(lv_event_t * e);
extern void action_keypadpress(lv_event_t * e);
extern void action_btn_side(lv_event_t * e);
extern void action_btn_main(lv_event_t * e);
extern void action_btn_settings(lv_event_t * e);
extern void action_slupdate(lv_event_t * e);
extern void action_btn_slider(lv_event_t * e);

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_EVENTS_H*/