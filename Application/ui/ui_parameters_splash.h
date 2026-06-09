/**
 * @file  ui_parameters_splash.h
 * @brief Splash takeover for the Parameters sidebar tab.
 *
 * The Parameters tab has no real menu in the demo. When the user enters that
 * tab, the menu controls (buttons, title, close X) are hidden and the splash
 * image is shown scaled to the settings area.
 */
#ifndef APPLICATION_UI_UI_PARAMETERS_SPLASH_H
#define APPLICATION_UI_UI_PARAMETERS_SPLASH_H

#ifdef __cplusplus
extern "C" {
#endif

void UiParametersSplash_Show(void);
void UiParametersSplash_Hide(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_UI_UI_PARAMETERS_SPLASH_H */
