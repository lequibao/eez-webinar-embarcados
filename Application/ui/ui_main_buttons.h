/**
 * @file  ui_main_buttons.h
 * @brief Hold-to-repeat + audio feedback for the mainscreen temperature +/-
 *        buttons.
 *
 * EEZ generates a `LV_EVENT_PRESSED`-only handler that just calls
 * AppProcess_Inc/Dec once per click. We replace that handler at runtime so
 * that holding a +/- button keeps adjusting and each step plays the right
 * audio cue.
 *
 * UiMainButtons_Init() must run AFTER ui_init() (i.e. after the EEZ widgets
 * exist) so the EEZ-registered callback can be removed before ours is added.
 */
#ifndef APPLICATION_UI_UI_MAIN_BUTTONS_H
#define APPLICATION_UI_UI_MAIN_BUTTONS_H

#ifdef __cplusplus
extern "C" {
#endif

void UiMainButtons_Init(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_UI_UI_MAIN_BUTTONS_H */
