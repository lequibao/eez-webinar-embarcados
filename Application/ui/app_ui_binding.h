/**
 * @file  app_ui_binding.h
 * @brief Push app_context state into the EEZ-generated LVGL widgets.
 *
 * This is the single place where state crosses into the UI. Called once per
 * frame from lvglTask, after AppProcess_Tick has updated state. Does no
 * hardware I/O — pure LVGL writes and vars.c setter calls.
 */
#ifndef APPLICATION_UI_APP_UI_BINDING_H
#define APPLICATION_UI_APP_UI_BINDING_H

#ifdef __cplusplus
extern "C" {
#endif

void AppUi_PushToWidgets(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_UI_APP_UI_BINDING_H */
