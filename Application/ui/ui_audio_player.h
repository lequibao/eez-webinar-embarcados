#ifndef APPLICATION_UI_USERCODE_UI_AUDIO_PLAYER_H
#define APPLICATION_UI_USERCODE_UI_AUDIO_PLAYER_H

#include <stdbool.h>
#include <stdint.h>

#include "ui_hw_compat.h"
#include "audio/ui_audio.h"

#define UI_AUDIO_ADJUST_INCREASE_RELATIVE_VOLUME_PCT  10U
#define UI_AUDIO_ADJUST_DECREASE_RELATIVE_VOLUME_PCT  10U
#define UI_AUDIO_CLICK_RELATIVE_VOLUME_PCT            10U
#define UI_AUDIO_SELECT_RELATIVE_VOLUME_PCT           10U
#define UI_AUDIO_BACK_RELATIVE_VOLUME_PCT             10U
#define UI_AUDIO_ADJUST_PRIORITY                      120U

static inline void UiAudio_PlayRelative(const UiAudioAsset *asset,
                                        uint8_t relative_volume_pct,
                                        uint8_t priority)
{
    if (asset == NULL) {
        return;
    }

    if (relative_volume_pct > 100U) {
        relative_volume_pct = 100U;
    }

    (void)SvcAudio_PlayFlash(asset->samples,
                             asset->sample_count,
                             relative_volume_pct,
                             0,
                             priority);
}

static inline void UiAudio_PlayAdjustment(bool increase)
{
    const UiAudioAsset *asset = increase ? &ui_audio_increase
                                         : &ui_audio_decrease;
    const uint8_t relative_volume_pct =
        increase ? UI_AUDIO_ADJUST_INCREASE_RELATIVE_VOLUME_PCT
                 : UI_AUDIO_ADJUST_DECREASE_RELATIVE_VOLUME_PCT;

    UiAudio_PlayRelative(asset,
                         relative_volume_pct,
                         UI_AUDIO_ADJUST_PRIORITY);
}

static inline void UiAudio_PlayClick(void)
{
    UiAudio_PlayRelative(&ui_audio_click,
                         UI_AUDIO_CLICK_RELATIVE_VOLUME_PCT,
                         UI_AUDIO_ADJUST_PRIORITY);
}

static inline void UiAudio_PlaySelect(void)
{
    UiAudio_PlayRelative(&ui_audio_select,
                         UI_AUDIO_SELECT_RELATIVE_VOLUME_PCT,
                         UI_AUDIO_ADJUST_PRIORITY);
}

static inline void UiAudio_PlayBack(void)
{
    UiAudio_PlayRelative(&ui_audio_back,
                         UI_AUDIO_BACK_RELATIVE_VOLUME_PCT,
                         UI_AUDIO_ADJUST_PRIORITY);
}

#endif /* APPLICATION_UI_USERCODE_UI_AUDIO_PLAYER_H */
