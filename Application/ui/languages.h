#ifndef EEZ_LVGL_UI_LANGUAGES_H
#define EEZ_LVGL_UI_LANGUAGES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    UI_LANGUAGE_ENGLISH = 0,
    UI_LANGUAGE_PORTUGUESE,
    UI_LANGUAGE_SPANISH,
    UI_LANGUAGE_RUSSIAN,
    UI_LANGUAGE_GERMAN,
    UI_LANGUAGE_COUNT
} ui_language_t;

const char *Languages_Translate(const char *key);
void Languages_SetLanguage(ui_language_t language);
ui_language_t Languages_GetLanguage(void);
uint32_t Languages_GetRevision(void);

#ifdef __cplusplus
}
#endif

#endif /* EEZ_LVGL_UI_LANGUAGES_H */
