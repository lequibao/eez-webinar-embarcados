/**
 * @file  ui_hw_compat.h
 * @brief Hardware-API compatibility shim for the UI sources.
 *
 *  In firmware builds, includes the real services / BSP headers so
 *  `SvcAudio_*`, `BspLed_*`, `UiAudio_*` resolve to the actual
 *  implementations. In the EEZ Studio docker simulator build
 *  (compile with `-DEEZ_LVGL_SIMULATOR`), supplies no-op `static inline`
 *  stubs so the UI sources compile cleanly on desktop without dragging in
 *  HAL / FreeRTOS / hardware drivers.
 *
 *  Also re-exports `ui.h` so the screen loaders (`loadScreen`,
 *  `loadScreenImmediate`, `showOverlayHostScreen` — defined in ui.c for
 *  both flow and no-flow builds) are visible wherever this shim is
 *  included.
 *
 *  Any UI source that needs an audio cue, a backlight call, or a screen
 *  switch should `#include "ui_hw_compat.h"` instead of the underlying
 *  hardware header. Add new stubs here when the UI grows to touch more
 *  hardware APIs.
 */
#ifndef APPLICATION_UI_UI_HW_COMPAT_H
#define APPLICATION_UI_UI_HW_COMPAT_H

#include <stdint.h>

#include "screens.h"  /* enum ScreensEnum */
#include "ui.h"       /* loadScreenImmediate / showOverlayHostScreen */

#ifdef __cplusplus
extern "C" {
#endif

/* `loadScreen` is defined in ui.c (unconditionally, for both flow and
 *  no-flow builds) but isn't part of the EEZ-generated ui.h surface.
 *  Declared here so any source that includes the hw-compat shim can call it. */
void loadScreen(enum ScreensEnum screenId);

#ifdef EEZ_LVGL_SIMULATOR

/* -------- Simulator stubs ---------------------------------------------- */

typedef enum {
    SOUND_OK = 0,
    SOUND_BUSY,
    SOUND_ERROR
} SoundStatus;

static inline SoundStatus SvcAudio_PlayFlash(const int16_t *samples,
                                             uint32_t       sample_count,
                                             uint8_t        volume_pct,
                                             int8_t         repeat,
                                             uint8_t        priority) {
    (void)samples; (void)sample_count; (void)volume_pct;
    (void)repeat;  (void)priority;
    return SOUND_OK;
}

static inline void    SvcAudio_SetSongVolumePct(uint8_t volume_pct) { (void)volume_pct; }
static inline uint8_t SvcAudio_GetSongVolumePct(void)               { return 80U; }

static inline int BspLed_SetBacklight(uint8_t percent, uint32_t fade_ms) {
    (void)percent; (void)fade_ms;
    return 0;
}

/* UI audio cues — these mirror ui_audio_player.h's inline API so callers
 *  don't need their own ifdefs around UiAudio_Play* invocations. */
static inline void UiAudio_PlayClick(void)               { }
static inline void UiAudio_PlaySelect(void)              { }
static inline void UiAudio_PlayBack(void)                { }
static inline void UiAudio_PlayAdjustment(int increase)  { (void)increase; }

/* drv_time shim — ui_datetime.c needs a place to put a wall clock on the
 *  simulator. Storage lives on the desktop side via plain statics; the
 *  inline getters/setters mirror the firmware Time_* API surface used by
 *  ui_datetime.c. */
typedef enum {
    TIME_OK             = 0,
    TIME_ERR_NOT_INIT,
    TIME_ERR_HAL,
    TIME_ERR_LSE,
    TIME_ERR_INVALID_ARG,
    TIME_ERR_ADC,
} Time_Status_t;

typedef struct {
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  minute;
    uint8_t  second;
} Time_DateTime_t;

static inline Time_DateTime_t *_UiSimDateTime(void) {
    /* One desktop-process-wide instance, lazy-initialised to 2026-05-27 12:00:00
     * so the editor starts on a recognisable value rather than 1970. */
    static Time_DateTime_t s_dt = { 2026U, 5U, 27U, 12U, 0U, 0U };
    return &s_dt;
}

static inline Time_Status_t Time_GetDateTime(Time_DateTime_t *dt) {
    if (dt == NULL) return TIME_ERR_INVALID_ARG;
    *dt = *_UiSimDateTime();
    return TIME_OK;
}

static inline Time_Status_t Time_SetDateTime(const Time_DateTime_t *dt) {
    if (dt == NULL) return TIME_ERR_INVALID_ARG;
    *_UiSimDateTime() = *dt;
    return TIME_OK;
}

#else  /* !EEZ_LVGL_SIMULATOR — real firmware build */

#include "bsp_led.h"
#include "svc_audio.h"
#include "ui_audio_player.h"
#include "drv_time.h"

#endif /* EEZ_LVGL_SIMULATOR */

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_UI_UI_HW_COMPAT_H */
