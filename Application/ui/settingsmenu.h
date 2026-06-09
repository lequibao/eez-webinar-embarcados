#ifndef EEZ_LVGL_UI_SETTINGSMENU_H
#define EEZ_LVGL_UI_SETTINGSMENU_H

#include <stdbool.h>
#include <stdint.h>
#include <lvgl/lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MENU_BUTTON_COUNT 8U

#define SETTINGSMENU_BUTTON_INDEX_1 0U
#define SETTINGSMENU_BUTTON_INDEX_2 1U
#define SETTINGSMENU_BUTTON_INDEX_3 2U
#define SETTINGSMENU_BUTTON_INDEX_4 3U
#define SETTINGSMENU_BUTTON_INDEX_5 4U
#define SETTINGSMENU_BUTTON_INDEX_6 5U
#define SETTINGSMENU_BUTTON_INDEX_7 6U
#define SETTINGSMENU_BUTTON_INDEX_8 7U

typedef int32_t (*UiSliderHost_GetValueFn)(void *context);
typedef void (*UiSliderHost_SetValueFn)(int32_t value, void *context);

typedef struct {
    lv_obj_t *container;
    lv_obj_t *slider;
    lv_obj_t *sliderholder_image;
    lv_obj_t *minus_button;
    lv_obj_t *plus_button;
    int32_t min_value;
    int32_t max_value;
    int32_t step;
    UiSliderHost_GetValueFn get_value;
    UiSliderHost_SetValueFn set_value;
    void *context;
    bool sync_in_progress;
} UiSliderHost;

void SettingsMenu_Init(void);
void SettingsMenu_OpenRoot(void);
void ParametersMenu_OpenRoot(void);
void SettingsMenu_SetSidebarSelection(uint8_t which);
void SettingsMenu_HandleButton(uint8_t button_index);
void SettingsMenu_Back(void);
void SettingsMenu_LeaveScreen(void);
void ParametersMenu_LeaveScreen(void);
void SettingsMenu_Refresh(void);
void SettingsMenu_Tick(void);
void ParametersMenu_Tick(void);
void SettingsMenu_ApplyBrightnessPercent(uint8_t percent);
uint8_t SettingsMenu_GetBrightnessPercent(void);
const char *SettingsMenu_GetCurrentTitleKey(void);

/* Programmatic navigation: called by ui_restricted.c after a correct password
 * to advance the user past the restricted-access gate. */
void SettingsMenu_EnterRestricted(void);

/* Optional language action overrides (kept for legacy callers) */
void SettingsMenu_ActionLanguageEnglish(void);
void SettingsMenu_ActionLanguagePortuguese(void);
void SettingsMenu_ActionLanguageSpanish(void);
void SettingsMenu_ActionLanguageRussian(void);
void SettingsMenu_ActionLanguageGerman(void);

/* Optional enter hooks for detail/leaf screens — implemented in
 * ui_brightness.c (brightness, audio volume), ui_datetime.c (date/time),
 * ui_restricted.c (restricted access), ui_about.c (about), and
 * ui_alarms.c (alarm log). */
void SettingsMenu_OnEnterDisplayBrightness(void);
void SettingsMenu_OnEnterDateAndTime(void);
void SettingsMenu_OnEnterAudioVolume(void);
void SettingsMenu_OnEnterRestrictedAccess(void);
void SettingsMenu_OnEnterBlank(void);
void SettingsMenu_OnEnterAbout(void);
void SettingsMenu_OnEnterAlarmLog(void);
void ParametersMenu_OnEnterAudioVolume(void);

/* Detail-page teardown — called from SettingsMenu_LeaveScreen so every
 * dynamically-created detail UI gets a clean removal regardless of which
 * panel was active. Each callee returns immediately if its widgets are
 * not currently live. */
void UiAbout_LeaveScreen(void);
void UiAlarms_LeaveScreen(void);
void UiAlarms_Tick(void);
void UiDatetime_LeaveScreen(void);
void UiDatetime_Tick(void);
void UiRestricted_LeaveScreen(void);

/* Called by ui_theme when the dark/light theme is toggled. Re-applies theme
 * colours to whichever brightness/volume slider hosts are currently live. */
void UiBrightness_OnThemeChange(bool dark);

void UiSliderHost_Init(UiSliderHost *host,
                       int32_t min_value,
                       int32_t max_value,
                       int32_t step,
                       UiSliderHost_GetValueFn get_value,
                       UiSliderHost_SetValueFn set_value,
                       void *context);
bool UiSliderHost_Create(UiSliderHost *host,
                         lv_obj_t *parent,
                         lv_coord_t x,
                         lv_coord_t y);
void UiSliderHost_Destroy(UiSliderHost *host);
void UiSliderHost_Sync(UiSliderHost *host);
bool UiSliderHost_HandleSliderEvent(lv_event_t *e);
bool UiSliderHost_HandleButtonEvent(lv_event_t *e);

#ifdef __cplusplus
}
#endif

#endif /* EEZ_LVGL_UI_SETTINGSMENU_H */
