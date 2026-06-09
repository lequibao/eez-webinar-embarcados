# Buzzer Driver Module Development Project

## Project Overview

Development of a production-grade, hardware-agnostic passive buzzer driver for embedded systems.
Implemented in **C only**, following the same design philosophy as `led_driver` and `pushbutton`:
stateless algorithm, caller-owned state, compile-time configuration, no dynamic memory, fully reentrant.

The driver converts high-level sound commands (tone, beep, melody) into two hardware control values
that the caller writes to the timer peripheral:
- `arr` — Auto-Reload Register value (sets PWM period → frequency)
- `ccr` — Capture/Compare Register value (sets PWM duty cycle → volume)

The driver has **zero hardware dependencies** — it never calls HAL directly.

## Target Platform
- **MCU**: STM32U5G9ZJT6Q (Cortex-M33, 64 MHz)
- **Buzzer pin**: PB8 — TIM16 CH1 (PWM Generation, GPIO_SPEED_FREQ_HIGH, Fast Mode Plus)
- **Timer**: TIM16, Prescaler = 7 (÷8), Period = 0xFFFF, initial Pulse = 49
- **Timer clock**: APB2 = 64 MHz → TIM16 input clock = 64 MHz
- **Development / Testing**: Host-based (x86), GCC, CppUTest
- **Portability**: No HAL, no CMSIS, no platform headers inside the driver

## Language and Standards

| Language | Coding Standard | Test Framework |
|----------|----------------|----------------|
| C | Google C++ Style Guide (C subset) | CppUTest |

---

## Shared Dependency

This driver includes `sound_types.h` for `BuzzerNote`, `BuzzerMelody`, and `SoundStatus`.
See `sound/inc/sound_types.h` (recipe: `sound_types_claude.md`).
Do **not** redefine these types inside `buzzer_driver.h`.

---

## Module Responsibilities

On each `buzzer_update()` call, the driver:
1. Advances internal timing state
2. Computes the current `arr` (frequency → period) and `ccr` (volume → duty cycle)
3. Writes them into `state->arr` and `state->ccr`
4. Returns `SOUND_OK` or an error code

The **caller** writes `state->arr` and `state->ccr` to `TIM16->ARR` and `TIM16->CCR1`.
The driver never touches registers directly.

---

## Frequency → ARR Computation

```
TIM16 input clock = 64,000,000 Hz
Prescaler = 7  →  timer tick = 64,000,000 / 8 = 8,000,000 ticks/sec

ARR = (8,000,000 / frequency_hz) - 1

Examples:
  440 Hz (A4):  ARR = (8,000,000 / 440) - 1 = 18,181
  1000 Hz:      ARR = (8,000,000 / 1000) - 1 = 7,999
  262 Hz (C4):  ARR = (8,000,000 / 262) - 1 = 30,533
```

Valid frequency range: **20 Hz – 20,000 Hz** (audible range).
Frequencies outside this range → `SOUND_ERR_INVALID_PARAM`.
Frequency = 0 (REST) → driver sets `ccr = 0` (silent), ARR unchanged.

## Volume → CCR Computation

Passive buzzer volume is controlled by PWM duty cycle.
Maximum effective duty cycle is **50%** (square wave — beyond 50% sounds the same or worse).

```
CCR = (ARR + 1) * volume_pct / 200

  volume_pct = 100  →  CCR = (ARR+1)/2  = 50% duty
  volume_pct = 50   →  CCR = (ARR+1)/4  = 25% duty
  volume_pct = 0    →  CCR = 0           = silent
```

All arithmetic in `uint32_t` to avoid overflow.

---

## Features

| Feature | Included |
|---|---|
| Single tone (frequency, volume, duration) | ✅ |
| Rest / silence (frequency = 0) | ✅ |
| Single note with pause after | ✅ |
| Melody (array of `BuzzerNote`, finite or infinite repeat) | ✅ |
| Mid-melody stop | ✅ |
| Mid-melody volume change | ✅ |
| Beep presets (short, long, double, error) | ✅ (ROM table, application layer) |
| Simultaneous operation with I2S driver | ✅ (fully independent) |
| Hardware timer control | ❌ (caller's responsibility) |
| Interrupt / DMA | ❌ (not needed — tick-based sequencing) |

---

## API Design

### Core Update Function

```c
/*
 * Call at regular intervals (recommended: every 1–10 ms from a FreeRTOS task).
 * After this call, write state->arr to TIM16->ARR and state->ccr to TIM16->CCR1.
 * Returns SOUND_OK while playing, SOUND_OK with state->is_idle=true when done.
 */
SoundStatus buzzer_update(
    BuzzerState*        state,       // Caller-owned state (read/write)
    const BuzzerConfig* config,      // Compile-time config (read only)
    uint32_t            timestamp_ms // Current time in ms (HAL_GetTick() or FreeRTOS)
);
```

### Mode-Setting Functions

```c
/* Play a single tone. duration_ms=0 → play until buzzer_stop() is called. */
SoundStatus buzzer_play_tone(BuzzerState* state,
                              uint16_t     frequency_hz,
                              uint8_t      volume_pct,
                              uint32_t     duration_ms);

/* Play a single BuzzerNote (includes pause_ms after). */
SoundStatus buzzer_play_note(BuzzerState*      state,
                              const BuzzerNote* note);

/* Play a melody (ROM array of BuzzerNote). */
SoundStatus buzzer_play_melody(BuzzerState*         state,
                                const BuzzerMelody*  melody);

/* Change volume while playing (takes effect on next update tick). */
SoundStatus buzzer_set_volume(BuzzerState* state, uint8_t volume_pct);

/* Stop immediately — CCR set to 0, state cleared. */
SoundStatus buzzer_stop(BuzzerState* state);

/* Full reset — equivalent to memset(state, 0). */
SoundStatus buzzer_reset(BuzzerState* state);
```

### Key Principles
- **Stateless algorithm**: all per-buzzer state in caller-provided `BuzzerState`
- **No side effects**: setters write to state only; `buzzer_update()` produces outputs
- **Deterministic**: same inputs → same `arr`/`ccr`
- **No dynamic allocation**: zero heap usage
- **No global or static mutable state**
- **ISR-safe outputs**: caller writes `arr`/`ccr` from task context — no register races

---

## Data Structures

### BuzzerConfig (ROM, compile-time)
```c
typedef struct {
    uint32_t timer_clock_hz;     // TIM16 input clock after prescaler (= 8,000,000 Hz)
    uint16_t min_frequency_hz;   // Valid range floor (= 20)
    uint16_t max_frequency_hz;   // Valid range ceiling (= 20,000)
    uint8_t  max_volume_pct;     // Hardware ceiling (= 100)
} BuzzerConfig;

/* Compile-time instance */
static const BuzzerConfig kBuzzerConfig = {
    .timer_clock_hz   = 8000000u,
    .min_frequency_hz = 20u,
    .max_frequency_hz = 20000u,
    .max_volume_pct   = 100u,
};
```

### BuzzerState (RAM, caller-owned)
Must fit in ≤ 40 bytes. Exact fields TDD-driven.
```c
typedef struct {
    BuzzerPlayMode       mode;           // IDLE, TONE, NOTE, MELODY
    uint32_t             arr;            // Current ARR value → caller writes to TIM16->ARR
    uint16_t             ccr;            // Current CCR value → caller writes to TIM16->CCR1
    bool                 is_idle;        // true when nothing is playing
    uint32_t             note_start_ms;  // Timestamp when current note/tone started
    uint32_t             note_duration_ms;
    uint32_t             pause_end_ms;   // Timestamp when inter-note pause ends
    uint8_t              volume_pct;     // Active volume
    /* Melody sub-state */
    const BuzzerMelody*  melody;         // Active melody pointer (NULL if none)
    uint8_t              note_index;     // Current position in melody
    int8_t               repeat_count;   // Remaining repeats
} BuzzerState;
```

### BuzzerPlayMode (enum, internal)
```c
typedef enum {
    BUZZER_MODE_IDLE = 0,
    BUZZER_MODE_TONE,        // Continuous tone with optional duration
    BUZZER_MODE_NOTE_PAUSE,  // In the inter-note pause phase
    BUZZER_MODE_MELODY,      // Stepping through BuzzerMelody
} BuzzerPlayMode;
```

---

## Melody Sequencing State Machine

```
IDLE
  │  buzzer_play_melody()
  ▼
MELODY ──► compute ARR/CCR for notes[note_index]
  │        wait note.duration_ms
  │        → enter NOTE_PAUSE, wait note.pause_ms
  │        → advance note_index
  │        → if note_index == note_count:
  │              if repeat_count > 0: repeat_count--, note_index=0
  │              if repeat_count == 0: → IDLE
  │              if repeat_count == -1: note_index=0 (infinite)
  │
  │  buzzer_stop() at any time → IDLE, ccr=0
  ▼
IDLE
```

REST note (`frequency_hz = 0`): `ccr = 0` for `duration_ms`, then pause_ms, then advance.

---

## Project Structure

```
sound/
├── sound_types_claude.md              # Shared types recipe
├── buzzer_driver_claude.md            # This file
├── inc/
│   ├── sound_types.h                  # Shared: BuzzerNote, BuzzerMelody, SoundStatus
│   └── buzzer_driver.h                # Public API (compiled into STM32CubeIDE)
├── src/
│   └── buzzer_driver.c                # Implementation (compiled into STM32CubeIDE)
└── tests/                             # ← OUTSIDE STM32CubeIDE compile tree
    ├── CMakeLists.txt                 # Standalone host build (CppUTest)
    ├── test_buzzer_driver.cpp         # All unit tests
    └── mocks/
        └── buzzer_test_helpers.h      # Time injection, ARR/CCR capture helpers
```

> **Critical**: `tests/` must remain outside any folder scanned by STM32CubeIDE.
> Built independently on host. Only `inc/` and `src/` are compiled into the embedded project.

---

## Integration with STM32 Project

```c
/* Caller task (20 ms period FreeRTOS task): */
void BuzzerTask(void* arg) {
    static BuzzerState state = {0};
    uint32_t           arr, ccr;

    for (;;) {
        buzzer_update(&state, &kBuzzerConfig, HAL_GetTick());

        if (!state.is_idle) {
            __HAL_TIM_SET_AUTORELOAD(&htim16, state.arr);
            __HAL_TIM_SET_COMPARE(&htim16, TIM_CHANNEL_1, state.ccr);
        } else {
            __HAL_TIM_SET_COMPARE(&htim16, TIM_CHANNEL_1, 0); // silent
        }

        osDelay(10);  // 10 ms update period — sufficient for note timing accuracy
    }
}
```

**TIM16 must be started before the task runs:**
```c
HAL_TIM_PWM_Start(&htim16, TIM_CHANNEL_1);
```

**NVIC / FreeRTOS note:** `buzzer_update()` must never be called from an ISR.
The caller task has no minimum priority requirement — buzzer is non-critical.

---

## Development Process

### Phase 1: Requirements Analysis
- `requirements/buzzer_functional_requirements.md` (FR-BUZ-001, …)
- `requirements/buzzer_nonfunctional_requirements.md`

### Phase 2: Architecture and Design
- `architecture/buzzer_state_machine.md` — IDLE / TONE / NOTE_PAUSE / MELODY transitions
- `architecture/buzzer_frequency_math.md` — ARR/CCR formulas, range validation, REST handling
- `architecture/buzzer_api_design.md` — full function signatures with pre/post conditions

### Phase 3: TDD (CppUTest)

**Test groups (implement in order):**

1. **Initialization** — zero state, null pointer handling, `is_idle = true`
2. **Frequency math** — ARR correctness for known frequencies (A4=440, C4=262, 1kHz);
   REST (freq=0) → ccr=0; out-of-range → `SOUND_ERR_INVALID_PARAM`
3. **Volume math** — CCR = (ARR+1)*vol/200; vol=0 → ccr=0; vol=100 → 50% duty
4. **Tone tests** — duration_ms=0 plays until stop; finite duration auto-stops; mid-tone stop works
5. **Note tests** — single note plays for duration_ms then enters pause_ms then goes idle
6. **REST note tests** — ccr=0 during rest; timing still advances; next note plays correctly
7. **Melody tests** — steps through notes in order; pause_ms observed between notes; ends idle
8. **Melody repeat tests** — finite repeat count; infinite repeat; mid-melody stop
9. **Mid-play volume change** — `buzzer_set_volume()` takes effect on next update tick
10. **Reset tests** — `buzzer_reset()` zeroes all fields; `buzzer_stop()` silences and goes idle
11. **Error / boundary tests** — null pointers, freq=19, freq=20001, vol=101
12. **Timestamp rollover** — correct behavior around uint32_t wraparound

### Phase 4: Implementation
Write `buzzer_driver.c` to satisfy each test group in order.
No code written before a failing test requires it.

### Phase 5: Verification
- All tests pass on host
- `sizeof(BuzzerState) ≤ 40`
- Static analysis (cppcheck) clean
- Integration test: play scale (C4–C5) on target, verify pitch with phone tuner app

---

## Success Criteria

| Criterion | Target |
|---|---|
| All unit tests pass on host | 100% |
| Branch coverage | 100% |
| `sizeof(BuzzerState)` | ≤ 40 bytes |
| `sizeof(BuzzerConfig)` | ≤ 12 bytes |
| Execution time per `buzzer_update()` | < 30 CPU cycles @ 64 MHz |
| Zero dynamic memory allocation | Verified by cppcheck / nm |
| Zero global or static mutable state | Verified by code review |
| Builds with `-Wall -Wextra -Werror` | No warnings |
| Audible frequency accuracy | ≤ 1% error across 20–20,000 Hz range |
| Integrates into STM32CubeIDE without modification | `inc/` + `src/` only |

---

## Key Decisions Made

- [x] Two separate drivers — buzzer and I2S are independent modules sharing `sound_types.h`
- [x] Output model: `arr` + `ccr` values in state struct; caller writes to TIM16 registers
- [x] Frequency formula: `ARR = (timer_clock / freq) - 1` with `timer_clock = 8,000,000 Hz`
- [x] Volume formula: `CCR = (ARR+1) * vol_pct / 200` (max 50% duty cycle)
- [x] REST note: `frequency_hz = 0` → `ccr = 0`, timing still advances
- [x] Melody API: both single-note and melody-array APIs provided
- [x] Repeat: -1 = infinite, 0 = once, N = N times (same as LED driver)
- [x] Reset: `memset(state, 0)` — fully clean slate
- [x] Simultaneous with I2S: fully independent — no shared state or arbitration needed
- [x] Update period: 10 ms recommended — sufficient for note boundary accuracy
- [x] No DMA, no interrupts — tick-based sequencing is sufficient for buzzer
- [x] Validation: `static_assert` on ROM config fields; runtime `SOUND_ERR_INVALID_PARAM` for setter args
- [x] Test location: `tests/` outside STM32CubeIDE tree, standalone CMake + CppUTest

## Open Decisions (Resolve Before Implementation)

- [ ] Should `buzzer_play_tone()` with `duration_ms = 0` be "play forever" or return `SOUND_ERR_INVALID_PARAM`?
- [ ] Should a new `buzzer_play_*()` call while already playing silently preempt, or return `SOUND_ERR_BUSY`?
