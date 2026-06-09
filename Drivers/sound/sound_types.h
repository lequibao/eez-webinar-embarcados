/**
  ******************************************************************************
  * @file    sound_types.h
  * @brief   Shared data types for the audio service
  ******************************************************************************
  */
#ifndef SOUND_TYPES_H_
#define SOUND_TYPES_H_

#include <stdint.h>
#include <stdbool.h>

/* ---------- Unified return code ------------------------------------------ */
typedef enum {
    SOUND_OK = 0,
    SOUND_ERR_NULL_PTR,
    SOUND_ERR_INVALID_PARAM,
    SOUND_ERR_INVALID_CONFIG,
    SOUND_ERR_UNSUPPORTED,
    SOUND_ERR_BUSY,
    SOUND_ERR_BUFFER_EMPTY,
    SOUND_ERR_BUFFER_OVERFLOW,
} SoundStatus;

/* ---------- Common constants --------------------------------------------- */
#define SOUND_REPEAT_INFINITE  (-1)
#define SOUND_REPEAT_ONCE        0

#endif /* SOUND_TYPES_H_ */
