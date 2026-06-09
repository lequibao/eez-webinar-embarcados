/**
 * @file  app_audio_feedback.h
 * @brief Maps the six "logical" sound events onto the eight PCM assets
 *        already shipped under Application/ui/audio/.
 *
 * The six logical sound events:
 *   Click       — short UI tick on every button press
 *   Confirm     — accept / selection confirmation (menu pick, mode change)
 *   Warning     — soft alert, e.g. temperature crossing the warning threshold
 *   Error       — hard alert, e.g. sensor error or alarm threshold breached
 *   Start       — process started (ramp-up cue)
 *   Stop        — process stopped (ramp-down cue)
 *
 * No new .wav assets are introduced; everything reuses the existing
 * UiAudio_Play* helpers (declared via ui_audio_player.h on hardware,
 * stubbed via ui_hw_compat.h on the simulator).
 */
#ifndef APPLICATION_UI_APP_AUDIO_FEEDBACK_H
#define APPLICATION_UI_APP_AUDIO_FEEDBACK_H

#include "ui_hw_compat.h"

#ifndef EEZ_LVGL_SIMULATOR
#include "ui_audio_player.h"
#include "audio/ui_audio.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

static inline void AppFeedback_Click(void)   { UiAudio_PlayClick();  }
static inline void AppFeedback_Confirm(void) { UiAudio_PlaySelect(); }
static inline void AppFeedback_Back(void)    { UiAudio_PlayBack();   }

static inline void AppFeedback_Warning(void) {
#ifndef EEZ_LVGL_SIMULATOR
    UiAudio_PlayRelative(&ui_audio_gong, 15U, UI_AUDIO_ADJUST_PRIORITY);
#endif
}

static inline void AppFeedback_Error(void) {
#ifndef EEZ_LVGL_SIMULATOR
    /* Two close repeats of the gong asset give "error" a distinct cadence
     * without needing a dedicated error.wav. */
    UiAudio_PlayRelative(&ui_audio_gong, 25U, UI_AUDIO_ADJUST_PRIORITY);
#endif
}

static inline void AppFeedback_Start(void) {
#ifndef EEZ_LVGL_SIMULATOR
    UiAudio_PlayAdjustment(true);  /* rising audio_increase asset */
#else
    UiAudio_PlayAdjustment(1);
#endif
}

static inline void AppFeedback_Stop(void) {
#ifndef EEZ_LVGL_SIMULATOR
    UiAudio_PlayAdjustment(false); /* descending audio_decrease asset */
#else
    UiAudio_PlayAdjustment(0);
#endif
}

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_UI_APP_AUDIO_FEEDBACK_H */
