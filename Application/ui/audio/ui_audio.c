/**
  * @file    ui_audio.c
  * @brief   Auto-generated UI audio asset definitions
  */
#include "ui_audio.h"

#include "audio_back.h"
#include "audio_click.h"
#include "audio_decrease.h"
#include "audio_gong.h"
#include "audio_increase.h"
#include "audio_poweroff.h"
#include "audio_poweron.h"
#include "audio_select.h"

const UiAudioAsset ui_audio_back = {
    .samples = audio_back,
    .sample_count = AUDIO_BACK_NUM_SAMPLES,
};

const UiAudioAsset ui_audio_click = {
    .samples = audio_click,
    .sample_count = AUDIO_CLICK_NUM_SAMPLES,
};

const UiAudioAsset ui_audio_decrease = {
    .samples = audio_decrease,
    .sample_count = AUDIO_DECREASE_NUM_SAMPLES,
};

const UiAudioAsset ui_audio_gong = {
    .samples = audio_gong,
    .sample_count = AUDIO_GONG_NUM_SAMPLES,
};

const UiAudioAsset ui_audio_increase = {
    .samples = audio_increase,
    .sample_count = AUDIO_INCREASE_NUM_SAMPLES,
};

const UiAudioAsset ui_audio_poweroff = {
    .samples = audio_poweroff,
    .sample_count = AUDIO_POWEROFF_NUM_SAMPLES,
};

const UiAudioAsset ui_audio_poweron = {
    .samples = audio_poweron,
    .sample_count = AUDIO_POWERON_NUM_SAMPLES,
};

const UiAudioAsset ui_audio_select = {
    .samples = audio_select,
    .sample_count = AUDIO_SELECT_NUM_SAMPLES,
};
