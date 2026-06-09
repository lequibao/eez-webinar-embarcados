#ifndef EEZ_LVGL_UI_GUI_H
#define EEZ_LVGL_UI_GUI_H

#include <lvgl/lvgl.h>

#include "screens.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "languages.h"

#ifndef _
#define _(key) Languages_Translate((key))
#endif

void ui_init();
void ui_tick();

void loadScreen(enum ScreensEnum screenId);
void loadScreenImmediate(enum ScreensEnum screenId);
void showOverlayHostScreen(void);

#ifdef __cplusplus
}
#endif

#endif // EEZ_LVGL_UI_GUI_H