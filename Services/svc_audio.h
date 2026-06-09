/**
  ******************************************************************************
  * @file    svc_audio.h
  * @brief   Audio service — I2S flash playback (SAI1 DMA)
  *
  *          All public functions are thread-safe: they push a command onto an
  *          internal FreeRTOS queue. The audio task processes commands and
  *          drives the SAI peripheral via circular DMA.
  ******************************************************************************
  */
#ifndef SVC_AUDIO_H
#define SVC_AUDIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "sound_types.h"

/* ---------- Lifecycle ---------------------------------------------------- */
void SvcAudio_Start(void);

/* ---------- I2S speaker channel ------------------------------------------ */

/** Play PCM samples stored in flash (const array — lives forever). */
SoundStatus SvcAudio_PlayFlash(const int16_t *samples,
                               uint32_t       sample_count,
                               uint8_t        volume_pct,
                               int8_t         repeat,
                               uint8_t        priority);

/* ---------- Global ------------------------------------------------------- */
SoundStatus SvcAudio_StopAll(void);

/* ---------- Song-volume backing (used by SvcAudio_PlayFlash) ------------- */
/** Persistent song-volume percentage (0..100), applied by the I2S channel. */
void    SvcAudio_SetSongVolumePct(uint8_t volume_pct);
uint8_t SvcAudio_GetSongVolumePct(void);

#ifdef __cplusplus
}
#endif

#endif /* SVC_AUDIO_H */
