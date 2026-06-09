# Sound Types — Shared Header

## Purpose

`sound_types.h` is a **zero-implementation shared header** included by both `buzzer_driver` and
`i2s_audio_driver`. It defines the common data types for notes, melodies, and status codes so
both drivers speak the same language without creating a dependency between them.

It contains **only** `typedef`, `enum`, `#define`, and `struct` declarations.
No function prototypes. No global variables. No implementation.

## Target Platform
- **MCU**: STM32U5G9ZJT6Q (Cortex-M33, 64 MHz)
- **Standard**: C99, Google C++ Style Guide (C subset)
- **Dependencies**: `<stdint.h>`, `<stdbool.h>` only

---

## Contents

### SoundStatus — unified return code for both drivers

```c
typedef enum {
    SOUND_OK = 0,
    SOUND_ERR_NULL_PTR,          // NULL state or config pointer
    SOUND_ERR_INVALID_PARAM,     // Out-of-range parameter (freq=0, duration=0, etc.)
    SOUND_ERR_INVALID_CONFIG,    // Config field out of range
    SOUND_ERR_UNSUPPORTED,       // Feature not available for this driver/config
    SOUND_ERR_BUSY,              // Driver is already playing; call rejected
    SOUND_ERR_BUFFER_EMPTY,      // No audio data to play
    SOUND_ERR_BUFFER_OVERFLOW,   // Melody/buffer queue is full
} SoundStatus;
```

### BuzzerNote — single note for the buzzer

```c
typedef struct {
    uint16_t frequency_hz;   // Tone frequency in Hz (0 = silence / rest)
    uint16_t duration_ms;    // How long to play this note (> 0)
    uint8_t  volume_pct;     // Volume 0–100 (maps to PWM duty cycle)
    uint16_t pause_ms;       // Silence after note before next note (0 = none)
} BuzzerNote;
```

### BuzzerMelody — sequence of notes

```c
typedef struct {
    const BuzzerNote* notes;      // Pointer to ROM note array
    uint8_t           note_count; // Number of notes in array
    int8_t            repeat;     // -1 = infinite, 0 = once, N = N times
} BuzzerMelody;
```

### AudioBuffer — PCM buffer descriptor for I2S

```c
typedef struct {
    const int16_t* data;         // Pointer to PCM samples (ROM or RAM)
    uint32_t       sample_count; // Total number of samples (not bytes)
    uint32_t       sample_rate;  // e.g. 16000
    uint8_t        channels;     // 1 = mono, 2 = stereo
    uint8_t        bit_depth;    // 16 (only supported value in this project)
} AudioBuffer;
```

### Common constants

```c
#define SOUND_NOTE_REST          0u      // frequency_hz = 0 → silence
#define SOUND_REPEAT_INFINITE  (-1)
#define SOUND_REPEAT_ONCE        0

/* Standard musical note frequencies (Hz) — buzzer convenience macros */
#define NOTE_C4   262u
#define NOTE_D4   294u
#define NOTE_E4   330u
#define NOTE_F4   349u
#define NOTE_G4   392u
#define NOTE_A4   440u
#define NOTE_B4   494u
#define NOTE_C5   523u
/* … extend as needed */
```

---

## File Location

```
sound/
└── inc/
    └── sound_types.h    ← this file, included by both drivers
```

## Rules for the Agent

- Do **not** add function prototypes to this file.
- Do **not** include any HAL or platform headers.
- Do **not** add driver-specific fields to shared types — if only one driver needs a field,
  it belongs in that driver's own header.
- Keep the file idempotent: wrap everything in `#ifndef SOUND_TYPES_H_` guards.
