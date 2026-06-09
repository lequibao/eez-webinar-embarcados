# I2S Audio Driver Module Development Project

## Project Overview

Development of a production-grade I2S audio output driver for the MAX98360AENL amplifier.
Implemented in **C only**, following the same design philosophy as the other drivers in this project.

Unlike the buzzer driver, this driver **does** interface with HAL directly at the DMA/I2S boundary —
this is unavoidable for DMA double-buffering. However, all application-level logic (buffer selection,
source routing, volume scaling, state management) remains hardware-agnostic and fully testable on host.

The driver manages:
- I2S + GPDMA transmission of PCM audio buffers
- MAX98360A enable pin (SPK_EN — GPIO TBD, see hardware notes)
- Volume control via PCM sample scaling (software gain)
- Three audio source types: raw flash arrays, WAV file buffers, SD card streaming
- Double-buffered DMA for glitch-free continuous playback
- Callback + FreeRTOS notification on buffer completion

## Target Platform
- **MCU**: STM32U5G9ZJT6Q (Cortex-M33, 64 MHz)
- **Amplifier**: MAX98360AENL (I2S input, filterless Class D, 3.2W)
- **Interface**: SAI (configured as I2S master) — **peripheral TBD in CubeMX** (SAI1 or SAI2)
- **DMA**: GPDMA1 — **channel TBD** (GPDMA1 CH0 and CH1 currently used by JPEG)
- **SPK_EN pin**: labeled `SPK_EN` in `.ioc` — **pin TBD, not yet assigned in CubeMX**
- **PCM format**: 16,000 Hz / 16-bit / Mono
- **Development / Testing**: Host-based (x86), GCC, CppUTest (logic layer only)
- **Portability**: Business logic layer has no HAL — HAL calls isolated to `i2s_audio_hal.c`

## Language and Standards

| Language | Coding Standard | Test Framework |
|----------|----------------|----------------|
| C | Google C++ Style Guide (C subset) | CppUTest (logic layer), manual test for HAL layer |

---

## Hardware Notes — Action Required Before Implementation

The following must be configured in STM32CubeMX and verified before writing driver code:

| Item | Status | Action |
|---|---|---|
| SAI peripheral (SAI1 or SAI2) | ⚠️ Not configured in `.ioc` | Add SAI in CubeMX, configure as I2S Master TX, 16-bit, 16kHz |
| SAI GPIO pins (MCLK, SCK, SD, WS) | ⚠️ Not assigned | Assign in CubeMX after selecting SAI |
| GPDMA1 channel for SAI TX | ⚠️ Not assigned | CH0/CH1 used by JPEG — use CH2 or higher |
| SPK_EN GPIO | ⚠️ Pin not yet assigned | Assign GPIO output pin, label `SPK_EN`, active-high |
| SAI clock source | ✅ SAI1/SAI2 = 132 MHz (PLL2) in RCC | Verify 132 MHz → 16kHz MCLK divider in SAI config |

**SAI clock calculation for 16 kHz mono:**
```
SAI clock = 132 MHz (PLL2-P)
Target MCLK = 256 × fs = 256 × 16,000 = 4,096,000 Hz
MCLKDIV = 132,000,000 / 4,096,000 = 32.2 → use MCLKDIV = 32
Actual fs = 132,000,000 / (32 × 256) = 16,113 Hz  (≈ 0.7% error — acceptable)
```

---

## Shared Dependency

This driver includes `sound_types.h` for `AudioBuffer` and `SoundStatus`.
See `sound/inc/sound_types.h` (recipe: `sound_types_claude.md`).

---

## Architecture: Two-Layer Design

The driver is split into two files to isolate testable logic from HAL:

```
┌─────────────────────────────────────────────────────────┐
│              i2s_audio_driver.h / .c                    │
│   Logic layer — fully hardware-agnostic, host-testable  │
│                                                         │
│  • Source routing (flash / WAV / SD stream)             │
│  • PCM volume scaling (software gain)                   │
│  • Double-buffer management (ping / pong selection)     │
│  • WAV header parsing                                   │
│  • State machine (IDLE / PLAYING / PAUSED / STREAMING)  │
│  • Calls i2s_audio_hal.h for all hardware ops           │
└────────────────────────┬────────────────────────────────┘
                         │ calls
┌────────────────────────▼────────────────────────────────┐
│              i2s_audio_hal.h / .c                       │
│   HAL shim — thin wrapper, NOT unit tested on host      │
│                                                         │
│  • HAL_SAI_Transmit_DMA()                               │
│  • HAL_SAI_DMAStop()                                    │
│  • HAL_GPIO_WritePin() for SPK_EN                       │
│  • DMA complete / half-complete callbacks               │
│  • Posts FreeRTOS notification to audio task            │
└─────────────────────────────────────────────────────────┘
```

The HAL shim (`i2s_audio_hal.c`) is the **only** file that includes `stm32u5xx_hal.h`.
All other driver files include only `sound_types.h` and standard C headers.

---

## Double-Buffer (Ping-Pong) DMA Strategy

```
┌──────────┐    DMA transmitting     ┌──────────┐
│  Buffer A │ ──────────────────────► │  SAI TX  │ ──► MAX98360A ──► Speaker
└──────────┘                         └──────────┘
                                           │
                         DMA half-complete ISR fires
                                           │
                                           ▼
┌──────────┐                        CPU fills Buffer B
│  Buffer B │ ◄──────────────────────────────────────
└──────────┘
      │    DMA complete ISR fires (Buffer A done)
      │         DMA switches to Buffer B
      ▼
CPU fills Buffer A while DMA transmits Buffer B
```

- Two fixed-size RAM buffers: `ping_buf[AUDIO_DMA_BUFFER_SAMPLES]` and `pong_buf[...]`
- `AUDIO_DMA_BUFFER_SAMPLES` = 320 samples = 20 ms at 16 kHz (configurable via `#define`)
- ISR fires every 20 ms (half-complete) and 40 ms (complete)
- ISR calls callback and posts FreeRTOS notification — audio task refills the idle buffer

---

## Audio Source Types

### 1. Raw Flash Array
```c
/* ROM array — declare in application code */
extern const int16_t kAlarmSound[];
extern const uint32_t kAlarmSoundSampleCount;

i2s_audio_play_flash(&state, kAlarmSound, kAlarmSoundSampleCount, volume_pct, repeat);
```
- No parsing overhead
- Samples fed directly into DMA buffers with software gain applied
- Simplest path: preferred for short clips (beeps, alerts, prompts)

### 2. WAV File Buffer (parsed at runtime)
```c
/* Caller loads WAV bytes into RAM (e.g. from SD card read) */
i2s_audio_play_wav(&state, wav_buffer_ptr, wav_buffer_size_bytes, volume_pct);
```
- Driver parses the 44-byte WAV header to extract: sample rate, bit depth, channel count,
  data offset, and PCM data length
- Validates: must be PCM format (format tag 1), 16-bit, mono or stereo
- If stereo WAV: driver downmixes to mono on-the-fly (average L+R)
- Sample rate mismatch (WAV ≠ 16 kHz): driver rejects with `SOUND_ERR_INVALID_PARAM`
  (no resampling — ensure WAV files are prepared at 16 kHz)

### 3. SD Card Streaming (via HSPI1)
```c
i2s_audio_start_stream(&state, &stream_source);
```
- Caller provides a `AudioStreamSource` callback struct with `read()` and `seek()` function pointers
- Driver calls `read()` to fill each idle DMA buffer in the audio task
- SD access via HSPI1 (Octo-SPI flash is HSPI1 — **confirm SD is on a different interface or SDMMC**)
- Streaming is the most complex path — implement last, after flash and WAV paths are stable

---

## Volume Control

Software gain applied when filling DMA buffers — no hardware volume register on MAX98360A
(the device has no I2C/SPI control interface; gain is set by a resistor on SD_MODE pin).

```c
/* Scale each sample: output = (input * volume_pct) / 100
   Use int32_t intermediate to avoid 16-bit overflow */
int32_t scaled = ((int32_t)sample * volume_pct) / 100;
output = (int16_t)scaled;  // already in range since volume_pct ≤ 100
```

`volume_pct` range: 0–100. 0 = mute (fill buffer with zeros). 100 = full scale.
Volume change takes effect on the **next buffer fill** — up to 20 ms latency, acceptable.

---

## SPK_EN Pin Control

MAX98360A has a SD_MODE / enable pin. Drive it HIGH to enable the amplifier.

```c
/* Enable amplifier before starting DMA */
i2s_hal_set_spk_enable(true);   // HAL_GPIO_WritePin(SPK_EN_GPIO_Port, SPK_EN_Pin, GPIO_PIN_SET)

/* Disable after playback stops — reduces idle current draw */
i2s_hal_set_spk_enable(false);
```

Add a **startup delay of ≥ 10 ms** after enabling before sending audio data — the MAX98360A
requires settling time to avoid a pop/click at playback start.

---

## Callback + FreeRTOS Notification Design

```c
/* Application registers callback before starting playback */
typedef void (*I2sAudioCallback)(I2sAudioEvent event, void* user_data);

typedef enum {
    I2S_EVENT_BUFFER_HALF,    // Half of current DMA buffer consumed — refill idle half
    I2S_EVENT_BUFFER_COMPLETE,// Full buffer consumed — swap ping/pong
    I2S_EVENT_PLAYBACK_DONE,  // All data played, driver now idle
    I2S_EVENT_ERROR,          // DMA or SAI error
} I2sAudioEvent;

i2s_audio_set_callback(&state, my_audio_callback, user_data_ptr);
```

**ISR flow:**
1. DMA half/complete ISR fires (in `i2s_audio_hal.c`)
2. ISR calls registered callback with event type
3. ISR posts FreeRTOS notification: `xTaskNotifyFromISR(audio_task_handle, event, eSetBits, ...)`
4. Audio task wakes, reads event bits, refills idle buffer, calls `i2s_audio_update()`

**The callback and FreeRTOS notification fire together** — callback for lightweight ISR-safe
actions (e.g. toggle a scope pin), FreeRTOS notification to unblock the audio task for
buffer refill work that may take longer than is safe in an ISR.

---

## API Design

### Core Functions

```c
/* Initialize driver state. Must be called before any other function. */
SoundStatus i2s_audio_init(I2sAudioState*        state,
                            const I2sAudioConfig* config);

/* Call from audio task when FreeRTOS notification received.
   Advances state machine, refills idle DMA buffer. */
SoundStatus i2s_audio_update(I2sAudioState* state, uint32_t timestamp_ms);

/* Play raw PCM flash array. */
SoundStatus i2s_audio_play_flash(I2sAudioState*  state,
                                  const int16_t*  samples,
                                  uint32_t        sample_count,
                                  uint8_t         volume_pct,
                                  int8_t          repeat);

/* Play WAV buffer (parses header at call time). */
SoundStatus i2s_audio_play_wav(I2sAudioState* state,
                                const uint8_t* wav_data,
                                uint32_t       wav_size_bytes,
                                uint8_t        volume_pct);

/* Start SD card stream. */
SoundStatus i2s_audio_start_stream(I2sAudioState*          state,
                                    const AudioStreamSource* source,
                                    uint8_t                  volume_pct);

/* Change volume during playback (takes effect on next buffer fill). */
SoundStatus i2s_audio_set_volume(I2sAudioState* state, uint8_t volume_pct);

/* Pause — stop DMA, disable SPK_EN, preserve position. */
SoundStatus i2s_audio_pause(I2sAudioState* state);

/* Resume from paused position. */
SoundStatus i2s_audio_resume(I2sAudioState* state);

/* Stop immediately — DMA stopped, SPK_EN disabled, state cleared. */
SoundStatus i2s_audio_stop(I2sAudioState* state);

/* Register event callback. */
SoundStatus i2s_audio_set_callback(I2sAudioState*   state,
                                    I2sAudioCallback callback,
                                    void*            user_data);
```

---

## Data Structures

### I2sAudioConfig (ROM, compile-time)
```c
typedef struct {
    uint32_t sample_rate_hz;        // 16000
    uint8_t  bit_depth;             // 16
    uint8_t  channels;              // 1 (mono)
    uint16_t dma_buffer_samples;    // AUDIO_DMA_BUFFER_SAMPLES (e.g. 320)
    uint8_t  max_volume_pct;        // 100
    uint32_t spk_enable_delay_ms;   // ≥ 10 ms settle time after SPK_EN goes high
} I2sAudioConfig;
```

### I2sAudioState (RAM, caller-owned)
```c
typedef struct {
    I2sAudioMode      mode;              // IDLE / PLAYING / PAUSED / STREAMING
    I2sAudioSource    source_type;       // FLASH / WAV / STREAM
    uint8_t           volume_pct;
    bool              is_idle;

    /* Flash / WAV source */
    const int16_t*    pcm_data;          // Pointer to PCM samples
    uint32_t          pcm_sample_count;
    uint32_t          pcm_position;      // Current read position (samples)
    int8_t            repeat_count;

    /* WAV parser state */
    uint32_t          wav_data_offset;   // Byte offset to PCM data in WAV buffer
    uint32_t          wav_pcm_samples;

    /* Stream source */
    const AudioStreamSource* stream;

    /* DMA double-buffer */
    int16_t           ping_buf[AUDIO_DMA_BUFFER_SAMPLES];
    int16_t           pong_buf[AUDIO_DMA_BUFFER_SAMPLES];
    uint8_t           active_buf;        // 0 = ping transmitting, 1 = pong transmitting

    /* Callback */
    I2sAudioCallback  callback;
    void*             callback_user_data;

    uint32_t          playback_start_ms;
} I2sAudioState;
/* Note: ping_buf + pong_buf dominate size: 2 × 320 × 2 = 1280 bytes */
/* Total I2sAudioState expected: ~1340 bytes — allocate statically    */
```

---

## WAV Header Parser (internal)

Parses standard RIFF/WAV header. Rejects non-PCM, non-16-bit, non-16kHz formats.

```c
typedef struct {
    uint16_t audio_format;    // Must be 1 (PCM)
    uint16_t num_channels;    // 1 or 2
    uint32_t sample_rate;     // Must be 16000
    uint16_t bits_per_sample; // Must be 16
    uint32_t data_size;       // PCM data size in bytes
    uint32_t data_offset;     // Byte offset from start of buffer to PCM data
} WavHeader;

/* Returns SOUND_OK and fills out WavHeader, or SOUND_ERR_INVALID_PARAM on bad format */
static SoundStatus parse_wav_header(const uint8_t* buf,
                                     uint32_t       size,
                                     WavHeader*     out);
```

---

## Project Structure

```
sound/
├── sound_types_claude.md              # Shared types recipe
├── buzzer_driver_claude.md            # Buzzer recipe
├── i2s_audio_driver_claude.md         # This file
├── inc/
│   ├── sound_types.h                  # Shared types
│   ├── i2s_audio_driver.h             # Public API — logic layer
│   └── i2s_audio_hal.h               # HAL shim interface (mockable)
├── src/
│   ├── i2s_audio_driver.c             # Logic layer (no HAL)
│   └── i2s_audio_hal.c               # HAL shim (HAL calls here only)
└── tests/                             # ← OUTSIDE STM32CubeIDE compile tree
    ├── CMakeLists.txt
    ├── test_i2s_audio_driver.cpp      # Unit tests (logic layer — HAL mocked)
    ├── test_wav_parser.cpp            # WAV header parser tests
    └── mocks/
        ├── i2s_audio_hal_mock.h       # Mock HAL shim for host testing
        └── audio_test_helpers.h       # Buffer comparison, PCM generation helpers
```

---

## Development Process

### Phase 1: Requirements Analysis
- `requirements/i2s_functional_requirements.md` (FR-I2S-001, …)
- `requirements/i2s_nonfunctional_requirements.md`

### Phase 2: Architecture and Design
- `architecture/i2s_state_machine.md` — IDLE/PLAYING/PAUSED/STREAMING transitions
- `architecture/i2s_double_buffer.md` — ping-pong DMA fill/transmit cycle diagram
- `architecture/i2s_wav_parser.md` — RIFF chunk parsing algorithm
- `architecture/i2s_hal_interface.md` — HAL shim function signatures and mock strategy

### Phase 3: TDD (CppUTest — logic layer only, HAL mocked)

**Test groups (implement in order):**

1. **WAV parser tests** — valid WAV accepted; PCM format validated; data_offset correct;
   stereo WAV detected; non-16kHz WAV rejected; truncated header rejected
2. **Initialization tests** — state zeroed after init; null pointer handling
3. **Volume scaling tests** — `scale_sample()`: vol=100 → no change; vol=50 → half;
   vol=0 → zero; no overflow on INT16_MIN input
4. **Flash playback tests** — buffer filled with correct scaled samples; position advances;
   end of data → `is_idle = true`; repeat=-1 loops; repeat=N counts down
5. **WAV playback tests** — header parsed; PCM portion fed to buffer; stereo downmix correct
6. **Double-buffer tests** — ping filled on init; pong filled on half-complete event;
   ping refilled on complete event; no sample gaps at buffer boundary
7. **Pause / resume tests** — pause freezes position; resume continues from same sample
8. **Stop tests** — position reset; `is_idle = true`; HAL mock verifies DMA stop called
9. **Callback tests** — callback fires with correct event on half-complete and complete;
   FreeRTOS mock verifies `xTaskNotifyFromISR` called with correct bits
10. **SPK_EN tests** — enable called before first DMA start; delay observed; disable called after stop
11. **Volume change mid-playback** — takes effect on next buffer fill, not current
12. **Error tests** — null pointers; unsupported WAV format; buffer_samples=0 in config;
    DMA error event → `SOUND_ERR_*` status
13. **Stream tests** — `read()` callback called to fill each buffer; end-of-stream detected

### Phase 4: Implementation — in this order
1. `i2s_audio_hal.h` interface + `i2s_audio_hal_mock.h` mock (needed for TDD)
2. WAV parser (standalone, easiest to test)
3. Volume scaler
4. Flash PCM source + double-buffer engine
5. WAV source (reuses buffer engine, adds parser)
6. Callback + FreeRTOS notification
7. SPK_EN control with delay
8. Pause / resume
9. `i2s_audio_hal.c` (real HAL implementation — last, after logic is proven)
10. SD card streaming source

### Phase 5: Verification
- All host tests pass
- Static analysis (cppcheck) clean
- Manual target test: play 5-second WAV clip, verify no glitches on scope (I2S data line)
- Verify SPK_EN timing with logic analyzer

---

## FreeRTOS Integration

```c
/* Audio task — dedicated, medium priority */
void AudioTask(void* arg) {
    uint32_t notification_bits;

    /* Enable amplifier */
    i2s_hal_set_spk_enable(true);
    osDelay(15);  // MAX98360A settle time

    for (;;) {
        /* Block until DMA ISR notifies */
        xTaskNotifyWait(0, AUDIO_EVENT_ALL_BITS, &notification_bits, portMAX_DELAY);
        i2s_audio_update(&g_audio_state, HAL_GetTick());
    }
}
```

**Priority recommendation**: one level above `defaultTask` (osPriorityNormal + 1).
Audio buffer refill must complete within 20 ms (one DMA buffer period) — this is easily
achievable at any reasonable FreeRTOS priority.

**Stack**: audio task needs ≥ 1024 words (4 KB) to accommodate `I2sAudioState` on stack
or ensure `I2sAudioState` is declared statically (recommended).

---

## Success Criteria

| Criterion | Target |
|---|---|
| All logic layer unit tests pass on host | 100% |
| Branch coverage (logic layer) | 100% |
| `sizeof(I2sAudioState)` | ~1340 bytes (dominated by DMA buffers) |
| DMA buffer refill time | < 10 ms (half of 20 ms buffer period) |
| Audio glitch-free playback | Verified on scope — no gaps at buffer boundaries |
| Volume scaling overflow-free | Verified by INT16_MIN test case |
| WAV parser rejects bad formats | 100% of invalid inputs return error |
| Builds with `-Wall -Wextra -Werror` | No warnings |
| Integrates into STM32CubeIDE without modification | `inc/` + `src/` only |

---

## Key Decisions Made

- [x] Two separate drivers — I2S and buzzer are independent, share `sound_types.h`
- [x] Two-layer architecture — logic in `i2s_audio_driver.c`, HAL in `i2s_audio_hal.c`
- [x] PCM format: 16,000 Hz / 16-bit / Mono
- [x] Audio sources: raw flash PCM array + WAV parsed at runtime + SD card streaming
- [x] WAV validation: must be PCM, 16-bit, 16kHz; stereo downmixed to mono; no resampling
- [x] Volume: software gain on PCM samples; `(sample * vol_pct) / 100`; int32_t intermediate
- [x] DMA strategy: double-buffer (ping-pong); 320 samples (20 ms) per buffer
- [x] Buffer completion: callback fires AND FreeRTOS `xTaskNotifyFromISR` posts simultaneously
- [x] SPK_EN: GPIO output, active-high; enabled before DMA start with ≥10 ms settle delay
- [x] Reset: `i2s_audio_stop()` clears state; `i2s_audio_init()` for full re-initialization
- [x] Simultaneous with buzzer: fully independent — no shared resources
- [x] SD streaming: via HSPI1 or SDMMC — confirm interface before implementing streaming phase
- [x] Test strategy: host TDD for logic layer (HAL mocked); manual test for HAL layer on target

## Open Decisions (Resolve Before Implementation)

- [ ] SAI peripheral: SAI1 or SAI2? (check pin availability after CubeMX assignment)
- [ ] GPDMA1 channel for SAI TX: which channel number? (CH0/CH1 used by JPEG)
- [ ] SPK_EN GPIO pin: which pin? (labeled in schematic but not yet in `.ioc`)
- [ ] SD card interface: HSPI1 (shared with Octo-SPI flash — needs CS management) or SDMMC?
- [ ] Should `i2s_audio_play_flash()` with a new clip while already playing silently preempt, or return `SOUND_ERR_BUSY`?
- [ ] Should stereo WAV downmix be (L+R)/2 average or left-channel-only?
