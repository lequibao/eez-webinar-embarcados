# LED Driver Module Development Project

## Project Overview

Development of a production-grade, hardware-agnostic LED output-control module for embedded systems.
The module is implemented in **C only**, following the same design philosophy as the pushbutton module:
stateless algorithm, caller-owned state, compile-time configuration, no dynamic memory, fully reentrant.

The module has two layers, both living in the same `led_driver.h` / `led_driver.c` files:

**Single-channel layer** — converts high-level LED commands (on, off, blink, pulse, one-shot, pattern)
into one normalized duty-cycle value (0–100) that the caller maps to hardware (GPIO, PWM, LPTIM, etc.).

**RGB layer** — a thin coordinator on top of three single-channel instances. Accepts a color (hex
`0xRRGGBB` at the API, stored as `{r, g, b}` internally) and orchestrates the R, G, B channels
together to express color-aware modes (solid color, blink, pulse/breathe, crossfade). The RGB layer
adds no duplicated timing logic — it delegates entirely to the single-channel engine per channel.

The module has zero hardware dependencies.

## Target Platform
- **Primary Target**: STM32U5G9ZJT6Q (Cortex-M33, 64 MHz) — but fully hardware-agnostic
- **Development / Testing**: Host-based (x86 Linux/Windows), built with GCC, tested with CppUTest
- **Portability**: No HAL, no CMSIS, no platform headers inside the module

## Language and Standards

| Language | Coding Standard   | Test Framework |
|----------|-------------------|----------------|
| C        | Google C++ Style Guide (C subset) | CppUTest |

---

## Module Responsibilities

The module accepts a **mode command** and a **timestamp**, updates the caller-provided state object,
and returns the **current output level** (0–100 duty cycle). The caller is responsible for:
- Calling `led_update()` at regular or event-driven intervals
- Reading the returned duty-cycle value and writing it to hardware
- Managing LED state objects (one per LED, statically allocated by caller)

The module does **not** control hardware directly.

---

## Features

### Single-Channel LED
| Feature | Included |
|---|---|
| On (constant, full or dimmed brightness) | ✅ |
| Off | ✅ |
| Blink (symmetric or asymmetric on/off timing) | ✅ |
| Pulse / Fade (brightness ramp up/down) | ✅ |
| One-shot (on for a fixed duration, then off) | ✅ |
| Pattern (caller-defined sequence of steps) | ✅ |
| Repeat count (finite or infinite loop) | ✅ |
| Brightness scaling (0–100%) | ✅ |
| Transition time on any mode/brightness change (0 = instant) | ✅ |
| Multiple LEDs | ✅ (caller manages instances) |
| Runtime reconfiguration (mode change mid-operation) | ✅ |
| Hardware PWM / GPIO abstraction | ❌ (caller's responsibility) |
| Gamma correction | ❌ (out of scope) |

### RGB LED (coordinates three single-channel instances)
| Feature | Included |
|---|---|
| Solid color (set and hold a specific color) | ✅ |
| Color off | ✅ |
| Blink with a specific color | ✅ |
| Pulse / breathe with a specific color | ✅ |
| Crossfade (smooth transition from color A to color B) | ✅ |
| Crossfade repeat: ping-pong (A→B→A→B→…) | ✅ |
| Transition time on color/brightness/on-off change (0 = instant) | ✅ |
| Repeat count on all RGB modes | ✅ |
| Color specified as hex `0xRRGGBB` (API convenience) | ✅ |
| Color stored as `RgbColor {uint8_t r, g, b}` (internal) | ✅ |
| Color pattern sequence | ❌ (use crossfade ping-pong + repeat for sequencing) |
| Gamma correction | ❌ (out of scope) |

---

## API Design

### Single-Channel API

#### Core Update Function

```c
LedStatus led_update(
    LedState*        state,        // Caller-owned state object (read/write)
    const LedConfig* config,       // Compile-time configuration (read only)
    uint32_t         timestamp_ms  // Current time in milliseconds
);
```

Returns a status code. The caller reads `state->output_level` (0–100) after each call.

#### Mode-Setting Functions

Every setter accepts `transition_ms` as its **last parameter**:
- `transition_ms = 0` → immediate change (default, no ramp)
- `transition_ms > 0` → linearly interpolate `output_level` from the current level to the
  new mode's initial level over `transition_ms` milliseconds, then enter the new mode normally

The transition is a **one-shot ramp** stored as a sub-state inside `LedState`. It does not repeat
and does not affect the target mode's own timing once the transition completes.

```c
/* Turn on at brightness_pct. transition_ms=0 → instant. */
LedStatus led_set_on(LedState* state, uint8_t brightness_pct, uint32_t transition_ms);

/* Turn off. transition_ms=0 → instant; >0 → fade to off over transition_ms. */
LedStatus led_set_off(LedState* state, uint32_t transition_ms);

/* Change brightness while staying in current mode. transition_ms=0 → instant. */
LedStatus led_set_brightness(LedState* state, uint8_t brightness_pct, uint32_t transition_ms);

/* Blink between brightness_pct and off. transition_ms = ramp into first ON phase. */
LedStatus led_set_blink(LedState* state,
                         uint8_t   brightness_pct,
                         uint32_t  on_ms,
                         uint32_t  off_ms,
                         int32_t   repeat_count,
                         uint32_t  transition_ms);

/* Pulse: ramp up to brightness_pct, hold, ramp down, repeat.
   transition_ms = ramp from current level to start of pulse. */
LedStatus led_set_pulse(LedState* state,
                         uint8_t   brightness_pct,
                         uint32_t  rise_ms,
                         uint32_t  hold_ms,
                         uint32_t  fall_ms,
                         int32_t   repeat_count,
                         uint32_t  transition_ms);

/* One-shot: on for duration_ms then off. transition_ms = fade in. */
LedStatus led_set_oneshot(LedState* state,
                           uint8_t   brightness_pct,
                           uint32_t  duration_ms,
                           uint32_t  transition_ms);

/* Pattern: step through ROM table. transition_ms = ramp into first step. */
LedStatus led_set_pattern(LedState*            state,
                           const LedPatternStep* steps,
                           uint8_t               step_count,
                           int32_t               repeat_count,
                           uint32_t              transition_ms);

/* Full reset: output → 0, mode → OFF, all sub-state cleared. Always immediate. */
LedStatus led_reset(LedState* state);
```

#### Transition Sub-State Behavior

When `transition_ms > 0` is passed to any setter:
1. The setter snapshots `state->output_level` as `transition_start_level`
2. Computes `transition_target_level` = the first output level of the incoming mode
   (e.g., `brightness_pct` for ON, `0` for OFF, `0` for the dark phase of blink)
3. Sets an internal `LED_MODE_TRANSITION` sub-mode with its own `transition_start_ms`
4. On each `led_update()` call during the transition, output is interpolated linearly
5. When `elapsed ≥ transition_ms`, the transition ends and the actual mode takes over,
   with `mode_start_ms` set to the moment the transition completed

Transition is **always linear** — no easing curves.
If a new setter is called while a transition is in progress, the transition is **abandoned**
immediately and the new setter's transition (if any) starts from the current `output_level`.

Mode changes take effect on the **next** `led_update()` call (no immediate hardware write from setter).

### RGB API

#### Color Types
```c
/* Internal representation — 3 bytes, no padding needed */
typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} RgbColor;

/* Convenience macro: convert 0xRRGGBB literal to RgbColor */
#define RGB_FROM_HEX(hex) \
    ((RgbColor){ .r = ((hex) >> 16) & 0xFF, \
                 .g = ((hex) >>  8) & 0xFF, \
                 .b = ((hex)      ) & 0xFF })

/* Predefined colors (compile-time constants in led_driver.h) */
#define RGB_RED     RGB_FROM_HEX(0xFF0000)
#define RGB_GREEN   RGB_FROM_HEX(0x00FF00)
#define RGB_BLUE    RGB_FROM_HEX(0x0000FF)
#define RGB_WHITE   RGB_FROM_HEX(0xFFFFFF)
#define RGB_OFF     RGB_FROM_HEX(0x000000)
/* … add more as needed */
```

#### RGB Core Update Function
```c
/*
 * Must be called once per update tick.
 * Internally calls led_update() on each of the three channel states.
 * After this call, read state->ch[LED_CH_R/G/B].output_level for hardware writes.
 */
LedStatus rgb_led_update(
    RgbLedState*        state,        // Caller-owned RGB state (wraps 3 LedState)
    const RgbLedConfig* config,       // Compile-time configuration (wraps 3 LedConfig)
    uint32_t            timestamp_ms
);
```

#### RGB Mode-Setting Functions

Every RGB setter also accepts `transition_ms` as its last parameter, with identical semantics
to the single-channel layer. The transition is applied **per-channel** — each channel
interpolates independently from its current `output_level` to the new mode's first level.
This means an RGB transition from any arbitrary current color to a new color is inherently
a per-channel crossfade for the duration of `transition_ms`.

```c
/* Solid color — hold at color indefinitely.
   transition_ms=0 → instant snap; >0 → crossfade from current color to target. */
LedStatus rgb_led_set_color(RgbLedState* state, RgbColor color, uint32_t transition_ms);

/* Convenience: accepts hex literal. rgb_led_set_color_hex(state, 0xFF8C00, 200) */
LedStatus rgb_led_set_color_hex(RgbLedState* state, uint32_t hex_color, uint32_t transition_ms);

/* Off — all channels to 0. transition_ms=0 → instant; >0 → fade to black. */
LedStatus rgb_led_set_off(RgbLedState* state, uint32_t transition_ms);

/* Blink between color and off.
   transition_ms = ramp into first ON phase (per-channel). */
LedStatus rgb_led_set_blink(RgbLedState* state,
                              RgbColor  color,
                              uint32_t  on_ms,
                              uint32_t  off_ms,
                              int32_t   repeat_count,
                              uint32_t  transition_ms);

/* Pulse / breathe: ramp all channels up to color, hold, ramp down, repeat.
   transition_ms = per-channel ramp from current level to start of pulse. */
LedStatus rgb_led_set_pulse(RgbLedState* state,
                              RgbColor  color,
                              uint32_t  rise_ms,
                              uint32_t  hold_ms,
                              uint32_t  fall_ms,
                              int32_t   repeat_count,
                              uint32_t  transition_ms);

/* Crossfade between color_a and color_b over duration_ms.
   Ping-pong repeat: A→B, B→A, A→B, … (direction reverses each cycle).
   repeat_count applies to the number of A↔B half-cycles:
     repeat_count = -1 → infinite ping-pong
     repeat_count =  1 → A→B once (no return)
     repeat_count =  2 → A→B→A
   transition_ms = per-channel ramp from current color to color_a before crossfade starts.
   If transition_ms = 0 and current color ≠ color_a, jump immediately to color_a. */
LedStatus rgb_led_set_crossfade(RgbLedState* state,
                                  RgbColor  color_a,
                                  RgbColor  color_b,
                                  uint32_t  duration_ms,
                                  int32_t   repeat_count,
                                  uint32_t  transition_ms);

/* Reset all channels to off, clear all sub-state. Always immediate. */
LedStatus rgb_led_reset(RgbLedState* state);
```

#### RGB Channel Index (for reading output after update)
```c
typedef enum {
    LED_CH_R = 0,
    LED_CH_G = 1,
    LED_CH_B = 2,
    LED_CH_COUNT = 3,
} LedChannelIndex;

/* Caller reads hardware outputs like this after rgb_led_update(): */
// uint8_t r = state->ch[LED_CH_R].output_level;  // → LPTIM3 CH1 compare
// uint8_t g = state->ch[LED_CH_G].output_level;  // → LPTIM2 CH2 compare
// uint8_t b = state->ch[LED_CH_B].output_level;  // → LPTIM2 CH1 compare
```

### Key Principles
- **Stateless algorithm**: All per-LED state in caller-provided `LedState` object
- **No side effects**: Setters write to state only; `led_update()` reads config + state, writes state, returns status
- **Deterministic**: Same inputs always produce same `output_level`
- **Reentrant**: Multiple LEDs updated in any order, from any task
- **ISR-safe**: `led_update()` is non-blocking and does not call FreeRTOS APIs
- **No dynamic allocation**: Zero heap usage
- **No global or static state**

---

## Data Structures (Design Guidance)

### LedOutputType (enum)
```c
typedef enum {
    LED_OUTPUT_DIGITAL = 0,  // GPIO — output_level is always 0 or 100, no fade, no brightness
    LED_OUTPUT_PWM     = 1,  // PWM / LPTIM — output_level is 0–100, full fade and brightness support
} LedOutputType;
```

### LedConfig (ROM, compile-time, per LED)
```c
typedef struct {
    LedOutputType output_type;        // DIGITAL or PWM — governs which features are available
    uint8_t       active_polarity;    // 1 = active-high, 0 = active-low
    uint8_t       max_brightness_pct; // PWM only: hardware ceiling (0–100). Ignored for DIGITAL.
    uint16_t      update_interval_ms; // PWM only: expected call period for interpolation accuracy.
} LedConfig;
/* sizeof(LedConfig) = 8 bytes (1 + 1 + 1 + 1 pad + 2 = 6, round to 8 with alignment) */
```

### LedPatternStep (ROM, caller-defined pattern table)

For `LED_OUTPUT_DIGITAL` LEDs, `level_pct` is treated as a boolean: 0 = OFF, any non-zero = ON.
For `LED_OUTPUT_PWM` LEDs, `level_pct` is the exact duty-cycle (0–100).
There is no per-step `fade_ms` — pattern steps are always hard cuts regardless of output type.

```c
typedef struct {
    uint8_t  level_pct;   // PWM: duty-cycle 0–100. Digital: 0=OFF, >0=ON.
    uint16_t duration_ms; // How long to hold this level before advancing to next step.
} LedPatternStep;
```

### Output Type Capability Rules

These rules are enforced by the module at the setter level.

| Feature | `LED_OUTPUT_DIGITAL` | `LED_OUTPUT_PWM` |
|---|---|---|
| `led_set_on()` | ✅ brightness_pct ignored — always full ON | ✅ brightness_pct applied |
| `led_set_off()` | ✅ transition_ms ignored — always instant | ✅ fade-to-off supported |
| `led_set_brightness()` | ❌ returns `LED_ERR_UNSUPPORTED` | ✅ |
| `led_set_blink()` | ✅ brightness_pct and transition_ms ignored | ✅ full support |
| `led_set_pulse()` | ❌ returns `LED_ERR_UNSUPPORTED` | ✅ |
| `led_set_oneshot()` | ✅ brightness_pct and transition_ms ignored | ✅ full support |
| `led_set_pattern()` | ✅ level_pct treated as boolean; transition_ms ignored | ✅ full support |
| `transition_ms > 0` on any setter | silently clamped to 0 (instant snap) | ✅ ramp applied |
| `output_level` values produced | only 0 or 100 | 0–100 |

> **Implementation rule**: check `config->output_type` at the top of every setter.
> Return `LED_ERR_UNSUPPORTED` only for modes entirely meaningless on digital outputs
> (pulse, standalone brightness change). For supported modes, silently discard inapplicable
> parameters (transition_ms → 0, brightness_pct → 100) rather than erroring.

### LedMode (enum)
```c
typedef enum {
    LED_MODE_OFF = 0,
    LED_MODE_ON,
    LED_MODE_BLINK,
    LED_MODE_PULSE,        // PWM only — setter rejects on DIGITAL config
    LED_MODE_ONESHOT,
    LED_MODE_PATTERN,
    LED_MODE_TRANSITION,   // Internal: PWM only — active during a timed level change
} LedMode;
```

> `LED_MODE_TRANSITION` is an **internal** mode — never set directly by the caller.
> It is entered automatically when `transition_ms > 0` is passed to any setter.
> When the transition completes, the mode advances to the requested target mode.

### LedState (RAM, caller-owned, one per LED)
Must fit in ≤ 48 bytes (increased from 40 to accommodate transition sub-state).
Exact fields are TDD-driven — add only what tests require.
```c
typedef struct {
    LedMode    mode;                  // Current operating mode (including TRANSITION)
    LedMode    pending_mode;          // Mode to enter after transition completes
    uint8_t    output_level;          // Last computed output (0–100) — caller reads this
    uint8_t    brightness_pct;        // Active brightness scaling
    uint32_t   mode_start_ms;         // Timestamp when current mode was entered
    uint8_t    transition_start_level;// output_level snapshot at transition entry
    uint8_t    transition_target_level;// output_level at which transition hands off
    uint32_t   transition_duration_ms;// Total duration of active transition (0 = none)
    /* blink / pulse / pattern / pending mode params cached from setter call */
} LedState;
```

### LedStatus (return code enum)
```c
typedef enum {
    LED_OK = 0,
    LED_ERR_NULL_PTR,
    LED_ERR_INVALID_CONFIG,
    LED_ERR_INVALID_PARAM,
    LED_ERR_UNSUPPORTED,   // Feature not available for this output_type (e.g. pulse on DIGITAL)
} LedStatus;
```

### RGB Data Structures

#### RgbLedConfig (ROM, compile-time — wraps three LedConfig)
```c
typedef struct {
    LedConfig ch[LED_CH_COUNT];  // [0]=R, [1]=G, [2]=B
} RgbLedConfig;
/* sizeof(RgbLedConfig) = 3 × sizeof(LedConfig) ≤ 24 bytes */
```

#### RgbLedState (RAM, caller-owned — wraps three LedState + RGB sub-state)
```c
typedef struct {
    LedState ch[LED_CH_COUNT];   // [0]=R, [1]=G, [2]=B  ← per-channel engine state
    RgbMode  rgb_mode;           // Current RGB-level mode (solid, blink, pulse, crossfade)
    RgbColor target_color;       // Active target color {r, g, b}
    RgbColor start_color;        // Crossfade color_a (also used as transition start color)
    RgbColor end_color;          // Crossfade color_b
    uint8_t  crossfade_dir;      // Ping-pong direction: 0 = A→B, 1 = B→A
    uint32_t mode_start_ms;      // Timestamp when current RGB mode was entered
    int32_t  repeat_count;       // Remaining half-cycles (-1 = infinite)
    /* timing params cached from last setter call */
    uint32_t param_on_ms;
    uint32_t param_off_ms;
    uint32_t param_rise_ms;
    uint32_t param_hold_ms;
    uint32_t param_fall_ms;
    uint32_t param_duration_ms;
} RgbLedState;
/* Target: sizeof(RgbLedState) ≤ 3×48 + 52 = 196 bytes                        */
/* If LedState is tuned lean, expect closer to 3×32 + 52 = 148 bytes           */
/* Exact field list is TDD-driven — remove fields that no test needs            */
```

#### RgbMode (enum)
```c
typedef enum {
    RGB_MODE_OFF = 0,
    RGB_MODE_SOLID,
    RGB_MODE_BLINK,
    RGB_MODE_PULSE,
    RGB_MODE_CROSSFADE,
} RgbMode;
```

#### Crossfade Computation Rule
Per-channel interpolation at elapsed time `t` within `duration_ms`:
```
channel_level = start_ch + (target_ch - start_ch) × t / duration_ms
```
Computed in integer arithmetic using `int32_t` intermediates to avoid overflow.
`output_level` is clamped to [0, 100] after scaling.

#### Ping-Pong Crossfade State Machine
```
repeat_count = N half-cycles  (−1 = infinite)

Each half-cycle:
  dir=0: interpolate ch[i] from start_color[i] to end_color[i]   over duration_ms
  dir=1: interpolate ch[i] from end_color[i]   to start_color[i] over duration_ms

At end of half-cycle:
  if repeat_count > 0: repeat_count--
  if repeat_count == 0: settle at current end color → enter RGB_MODE_SOLID
  if repeat_count == -1: continue forever
  flip crossfade_dir (0↔1), reset mode_start_ms to current timestamp
```

---

## Configuration Parameters (Per LED)

### Shared (all output types)
| Parameter | Range | Notes |
|---|---|---|
| output_type | `LED_OUTPUT_DIGITAL` or `LED_OUTPUT_PWM` | Governs available features |
| active_polarity | 0 or 1 | 0 = active-low, 1 = active-high |
| Blink on_ms | > 0 | Duration of ON phase |
| Blink off_ms | > 0 | Duration of OFF phase |
| One-shot duration_ms | > 0 | ON duration before auto-OFF |
| repeat_count | -1 = ∞, 0 = run once, N = N times | |
| Pattern steps | array + count | Caller-defined, stored in ROM |

### PWM only (ignored / rejected on `LED_OUTPUT_DIGITAL`)
| Parameter | Range | Notes |
|---|---|---|
| max_brightness_pct | 0–100 | Hardware ceiling; output clamped to this |
| update_interval_ms | > 0 | Expected call period; informs interpolation step size |
| brightness_pct (setter arg) | 0–100 | Scales ON-phase output level |
| transition_ms (setter arg) | 0 = instant, > 0 = ramp duration | |
| Pulse rise_ms | ≥ 0 | Ramp-up duration (0 = instant) |
| Pulse fall_ms | ≥ 0 | Ramp-down duration (0 = instant) |
| Pulse hold_ms | ≥ 0 | Hold at peak before fall |

---

## Timestamp Rollover Handling

- All timing computations use **elapsed time**: `elapsed = current_ms - reference_ms`
- With `uint32_t` milliseconds, rollover occurs at ~49.7 days
- Subtraction with unsigned 32-bit integers handles rollover correctly as long as elapsed time
  between calls never exceeds ~49.7 days (guaranteed in any real system)
- **No special rollover code needed** — document this assumption explicitly in the header

---

## Project Structure

```
led_driver/
├── claude.md                          # This file — agent instructions
├── inc/
│   └── led_driver.h                   # Public API: single-channel + RGB (compiled into STM32CubeIDE)
├── src/
│   └── led_driver.c                   # Implementation: single-channel + RGB (compiled into STM32CubeIDE)
└── tests/                             # ← OUTSIDE the STM32CubeIDE compile tree
    ├── CMakeLists.txt                 # Standalone host build (CppUTest)
    ├── test_led_driver.cpp            # Single-channel unit tests
    ├── test_rgb_led_driver.cpp        # RGB unit tests
    └── mocks/
        └── led_driver_test_helpers.h  # Test utilities (time injection, output capture)
```

> **Critical**: The `tests/` folder must remain **outside** any folder scanned by STM32CubeIDE.
> It is built independently on the host with CMake + CppUTest. The `inc/` and `src/` folders
> are the only deliverables compiled into the embedded project.

---

## Development Process

### Phase 1: Requirements Analysis
Define precise behavioral specifications — no user stories needed.

Deliverables:
- `requirements/functional_requirements.md` — numbered, verifiable requirements (FR-LED-001, …)
- `requirements/non_functional_requirements.md` — performance, memory, portability constraints

### Phase 2: Architecture and Design
Deliverables:
- `architecture/state_machine.md` — LED state transitions and output computation per mode
- `architecture/data_structures.md` — finalized struct layouts with size annotations
- `architecture/api_design.md` — complete function signatures with pre/post conditions

### Phase 3: Test-Driven Development (C + CppUTest)

**Test build** is a standalone CMake project in `tests/` that:
- Pulls in `../inc/led_driver.h` and `../src/led_driver.c` directly (no install step)
- Links against CppUTest
- Runs on host (`./tests/build/led_tests`)

Test categories (implement in this order):

**Single-channel tests (`test_led_driver.cpp`)**
1. **Initialization tests** — zero-initialized state, null pointer handling
2. **Digital Off / On tests** — output is always 0 or 100; brightness_pct ignored; transition_ms ignored
3. **Digital blink tests** — on/off phase timing; output only 0 or 100; repeat count
4. **Digital one-shot tests** — output goes to 100, then 0 after duration; no fade
5. **Digital pattern tests** — level_pct treated as boolean; hard cuts only
6. **Digital capability rejection tests** — `led_set_pulse()` and `led_set_brightness()` return `LED_ERR_UNSUPPORTED`; `transition_ms > 0` is silently ignored
7. **PWM Off / On tests** — brightness_pct applied; polarity inversion; max_brightness clamp
8. **PWM blink tests** — on/off phase timing, brightness_pct applied, repeat count (finite and infinite)
9. **PWM pulse tests** — linear interpolation during rise/fall, hold phase, repeat
10. **PWM pattern tests** — level_pct 0–100, step sequencing, step boundary transitions, repeat
11. **PWM brightness tests** — `led_set_brightness()` changes level while staying in mode
12. **Transition tests** — PWM only: `transition_ms=0` is instant; ramp is linear; mid-ramp interrupt abandons ramp; ramp hands off to pending mode at correct timestamp
13. **Mode-change tests** — changing mode mid-cycle on both DIGITAL and PWM configs
14. **Error / boundary tests** — null pointers, zero durations, max_brightness_pct clamp, invalid output_type
15. **Timestamp rollover tests** — verify correct behavior around uint32_t wraparound

**RGB tests (`test_rgb_led_driver.cpp`)**
16. **RGB initialization tests** — all three channels zero, null pointer handling
17. **Solid color tests** — correct r/g/b output_level from hex and struct inputs, named color macros
18. **RGB off tests** — all three channels output 0
19. **RGB blink tests** — all three channels blink in sync at correct on/off levels
20. **RGB pulse tests** — all three channels ramp proportionally to target color, hold, ramp down
21. **Crossfade tests** — per-channel linear interpolation at t=0, t=mid, t=end
22. **Ping-pong tests** — direction flips at end of each half-cycle; repeat_count decrements per half-cycle; settles at correct end color on finish
23. **RGB transition tests** — per-channel ramp from current color to new mode entry; mid-transition interrupt restarts from current level; `transition_ms=0` snaps instantly
24. **RGB mode-change tests** — crossfade interrupted by solid color, blink interrupted by pulse
25. **RGB error / boundary tests** — null state/config, zero duration crossfade, 0x000000 color

Each test must follow: **Arrange → Act → Assert**. No test helper hides assertions.

### Phase 4: Implementation
Write `led_driver.c` to satisfy each test group in order.
No code is written before a failing test requires it.

### Phase 5: Verification
- All tests pass on host
- Static analysis (cppcheck or similar) clean
- Verify `sizeof(LedState) ≤ 48`, `sizeof(LedConfig) ≤ 8`
- Manual integration test on STM32 target (one LED, all modes)

---

## Integration with STM32 Project (STM32U5G9ZJT6Q)

### Single-Channel LEDs
The caller maps `state->output_level` (0–100) to the appropriate HAL call:

| Label | Pin | Hardware | output_type | Caller mapping |
|---|---|---|---|---|
| LED_GREEN | PE2 | GPIO Output, PULLUP, active-high | `LED_OUTPUT_DIGITAL` | 0→`GPIO_PIN_RESET`, 100→`GPIO_PIN_SET` |
| LED_RED | PF2 | GPIO Output, PULLUP, active-high | `LED_OUTPUT_DIGITAL` | 0→`GPIO_PIN_RESET`, 100→`GPIO_PIN_SET` |
| LED_BLUE | PB4 | GPIO Output, PULLUP, active-high | `LED_OUTPUT_DIGITAL` | 0→`GPIO_PIN_RESET`, 100→`GPIO_PIN_SET` |
| LED_ORANGE | PB5 | GPIO Output, PULLUP, active-high | `LED_OUTPUT_DIGITAL` | 0→`GPIO_PIN_RESET`, 100→`GPIO_PIN_SET` |
| LED_YELLOW | PC13 | GPIO Output, PULLUP, active-high | `LED_OUTPUT_DIGITAL` | 0→`GPIO_PIN_RESET`, 100→`GPIO_PIN_SET` |
| LED_WHITE | PG15 | GPIO Output, PULLUP, active-high | `LED_OUTPUT_DIGITAL` | 0→`GPIO_PIN_RESET`, 100→`GPIO_PIN_SET` |

**Suggested compile-time config for digital LEDs (all identical):**
```c
static const LedConfig kDigitalLedConfig = {
    .output_type    = LED_OUTPUT_DIGITAL,
    .active_polarity = 1,
    .max_brightness_pct = 100,   // unused for DIGITAL, set for safety
    .update_interval_ms = 0,     // unused for DIGITAL
};
```

### RGB LED (PW_LED — single RgbLedState instance)
The three LPTIM-driven channels form one logical RGB LED.
The caller maps each channel's `output_level` to its LPTIM compare register after `rgb_led_update()`:

| RGB Channel | Label | Pin | Hardware | Caller mapping |
|---|---|---|---|---|
| `ch[LED_CH_R]` | PW_LEDR | PB0 | LPTIM3 CH1 PWM | `output_level` → compare register (linear) |
| `ch[LED_CH_G]` | PW_LEDG | PA7 | LPTIM2 CH2 PWM | `output_level` → compare register (linear) |
| `ch[LED_CH_B]` | PW_LEDB | PA4 | LPTIM2 CH1 PWM | `output_level` → compare register (linear) |

All three channels are active-high. Full PWM dimming is available on all three.

**Suggested compile-time config for the RGB LED:**
```c
static const RgbLedConfig kPwLedConfig = {
    .ch = {
        [LED_CH_R] = { .output_type = LED_OUTPUT_PWM, .active_polarity = 1, .max_brightness_pct = 100, .update_interval_ms = 20 },
        [LED_CH_G] = { .output_type = LED_OUTPUT_PWM, .active_polarity = 1, .max_brightness_pct = 100, .update_interval_ms = 20 },
        [LED_CH_B] = { .output_type = LED_OUTPUT_PWM, .active_polarity = 1, .max_brightness_pct = 100, .update_interval_ms = 20 },
    },
};
```

FreeRTOS integration note: call `rgb_led_update()` (and all single-channel `led_update()` calls)
from a dedicated low-priority task or from the idle hook at a fixed period (e.g., 20 ms).
Never call from an ISR. Each call is non-blocking and takes < 1 µs.

---

## Application Layer — LED Status Arbitration

> **This section describes a module that is OUT OF SCOPE for `led_driver`.
> It must be implemented as a separate module (`led_status.h` / `led_status.c`) sitting above the driver.**
> The driver has no knowledge of application conditions, priorities, or system state.
> The arbitration layer owns that logic and calls the driver setters as its output.

### Responsibility Boundary

```
┌─────────────────────────────────────────────────────┐
│               Application / System Tasks            │
│   (set conditions: DEVICE_ON, WARNING, ALERT, …)   │
└────────────────────────┬────────────────────────────┘
                         │ led_status_set_condition()
┌────────────────────────▼────────────────────────────┐
│           LED Status Arbitration Layer              │  ← led_status.h / led_status.c
│  • Maintains active condition per LED               │
│  • Priority table (ROM): condition → behavior       │
│  • Resolves highest-priority active condition       │
│  • Calls led_driver setters on condition change     │
└────────────────────────┬────────────────────────────┘
                         │ led_set_*() / rgb_led_set_*()
┌────────────────────────▼────────────────────────────┐
│                   LED Driver                        │  ← led_driver.h / led_driver.c
│  • Executes blink / pulse / crossfade / etc.        │
│  • Produces output_level per tick                   │
│  • No knowledge of application state                │
└────────────────────────┬────────────────────────────┘
                         │ state->output_level
┌────────────────────────▼────────────────────────────┐
│              Hardware Abstraction (caller)          │
│  • GPIO_WritePin / LPTIM compare register           │
└─────────────────────────────────────────────────────┘
```

### Core Concepts

**Condition** — a named application state that has a visual representation on one or more LEDs.
Each condition has a compile-time priority. Only one condition can be active per LED at a time,
but multiple conditions can be active across different LEDs simultaneously.

**Priority** — a compile-time integer. Higher number = higher priority. When a new condition
is activated on a LED, it is compared against the currently active condition's priority.
If it is higher, it immediately preempts and the driver is reconfigured. If lower, it is
ignored (the current higher-priority condition keeps running).
When the active condition is cleared, the next highest active condition takes over.

**Behavior** — the visual output associated with a condition, expressed as a `led_driver` setter
call and its parameters. Stored in ROM as a compile-time table.

### Data Structures (Application Layer)

```c
/* One entry in the priority table — stored in ROM */
typedef struct {
    uint8_t          priority;       // Higher = more important
    LedBehaviorType  behavior_type;  // ON, OFF, BLINK, PULSE, CROSSFADE, etc.
    RgbColor         color;          // RGB only: target color (ignored for single-channel)
    uint8_t          brightness_pct; // PWM only
    uint32_t         on_ms;          // Blink ON phase
    uint32_t         off_ms;         // Blink OFF phase
    uint32_t         transition_ms;  // Fade in/out on condition entry/exit
    /* … other behavior params as needed */
} LedConditionBehavior;

/* Runtime state — one per LED, caller-owned */
typedef struct {
    uint32_t active_conditions;      // Bitmask of currently active condition IDs
    uint8_t  current_priority;       // Priority of the condition currently driving the LED
} LedStatusState;
```

### Arbitration Rules

1. **Condition activation** (`led_status_set_condition(state, COND_X, true)`):
   - Set bit `COND_X` in `active_conditions`
   - If `priority[COND_X] > current_priority`: preempt — call driver setter immediately
   - If `priority[COND_X] ≤ current_priority`: record as active, do not change driver

2. **Condition deactivation** (`led_status_set_condition(state, COND_X, false)`):
   - Clear bit `COND_X` in `active_conditions`
   - If `COND_X` was the active condition: scan remaining active conditions for the next
     highest priority, call its driver setter; if none remain, call `led_set_off()`

3. **Tie-breaking**: if two conditions share the same priority, the one activated most recently
   wins. Implement with a `last_activated_ms` timestamp if needed, or simply define in the
   priority table that no two conditions share a priority (simpler and recommended).

### Example Priority Table (Illustrative — actual values defined per application)

```c
typedef enum {
    COND_IDLE       = 0,
    COND_DEVICE_ON  = 1,
    COND_WARNING    = 2,
    COND_ALERT      = 3,
    LED_COND_COUNT
} LedConditionId;

static const LedConditionBehavior kRgbLedConditions[LED_COND_COUNT] = {
    [COND_IDLE] = {
        .priority       = 0,
        .behavior_type  = LED_BEHAVIOR_OFF,
        .transition_ms  = 500,
    },
    [COND_DEVICE_ON] = {
        .priority       = 10,
        .behavior_type  = LED_BEHAVIOR_SOLID,
        .color          = RGB_FROM_HEX(0x00FF00),  // green
        .transition_ms  = 300,
    },
    [COND_WARNING] = {
        .priority       = 20,
        .behavior_type  = LED_BEHAVIOR_SOLID,
        .color          = RGB_FROM_HEX(0xFFAA00),  // yellow
        .transition_ms  = 150,
    },
    [COND_ALERT] = {
        .priority       = 30,
        .behavior_type  = LED_BEHAVIOR_BLINK,
        .color          = RGB_FROM_HEX(0xFF0000),  // red
        .on_ms          = 200,
        .off_ms         = 200,
        .transition_ms  = 0,                       // instant — alert is urgent
    },
};
```

With this table:
- Device turns on → `COND_DEVICE_ON` activated → RGB fades to green over 300 ms
- Warning occurs → `COND_WARNING` activated (priority 20 > 10) → RGB transitions to yellow
- Alert occurs → `COND_ALERT` activated (priority 30 > 20) → RGB immediately blinks red
- Alert cleared → `COND_WARNING` still active → RGB returns to yellow
- Warning cleared → `COND_DEVICE_ON` still active → RGB returns to green

### Implementation Notes for the Agent

- `led_status.h` / `led_status.c` are **not** part of this `led_driver` implementation task.
  They are a future module that depends on `led_driver` being complete.
- The driver must expose a clean enough API that the arbitration layer can call any setter
  at any time and the driver will handle the mid-cycle mode transition correctly — this is
  already guaranteed by the "mode changes accepted at any time" design decision.
- The `transition_ms` parameter on every setter is specifically designed to make arbitration
  transitions smooth: each condition entry/exit can specify its own fade duration independently.
- Do **not** add any condition/priority logic inside `led_driver.c`. If a future requirement
  seems to push priority logic into the driver, it belongs in `led_status.c` instead.

| Criterion | Target |
|---|---|
| All unit tests pass on host | 100% |
| Branch coverage | 100% |
| `sizeof(LedState)` | ≤ 48 bytes (transition sub-state included) |
| `sizeof(LedConfig)` | ≤ 8 bytes |
| `sizeof(RgbLedState)` | ≤ 3 × `sizeof(LedState)` + 52 bytes |
| `sizeof(RgbLedConfig)` | = 3 × `sizeof(LedConfig)` |
| Execution time per `led_update()` call | < 50 CPU cycles @ 64 MHz |
| Execution time per `rgb_led_update()` call | < 150 CPU cycles @ 64 MHz (3 channels) |
| Zero dynamic memory allocation | Verified by cppcheck / nm |
| Zero global or static mutable state | Verified by code review |
| Builds with `-Wall -Wextra -Werror` | No warnings |
| Integrates into STM32CubeIDE without modification | `inc/` + `src/` only |

---

## Key Decisions Made

- [x] Language: C only
- [x] Test framework: CppUTest (consistent with pushbutton module)
- [x] Test location: `tests/` directory, standalone CMake build, outside STM32CubeIDE tree
- [x] Output model: normalized duty-cycle 0–100 (hardware mapping is caller's responsibility)
- [x] No user stories — go directly to functional requirements
- [x] Time base: milliseconds, uint32_t, rollover-safe via unsigned subtraction
- [x] Configuration: const struct in ROM (compile-time), no runtime table changes
- [x] Repeat count: -1 = infinite, 0 = run once, N = N repetitions
- [x] Mode changes: accepted at any time, take effect on next `led_update()` call
- [x] RGB layer: same module as single-channel (`led_driver.h` / `led_driver.c`)
- [x] RGB strategy: `RgbLedState` wraps three `LedState` instances — no duplicated timing logic
- [x] RGB color format: hex `0xRRGGBB` at the API, stored as `{r, g, b}` struct internally
- [x] RGB features: solid color, off, blink, pulse/breathe, crossfade (no color pattern sequence)
- [x] Output type: `LED_OUTPUT_DIGITAL` vs `LED_OUTPUT_PWM` field in `LedConfig` — governs all feature availability
- [x] Digital LEDs: output_level is always 0 or 100; brightness, fade, pulse, and transition_ms are not supported
- [x] Digital pattern steps: level_pct treated as boolean (0 = OFF, non-zero = ON); always hard cuts
- [x] PWM LEDs: full feature set — brightness, pulse, transition, fade all supported
- [x] Capability violations: `LED_ERR_UNSUPPORTED` returned for pulse/brightness on DIGITAL; transition_ms silently clamped to 0 on DIGITAL for supported modes
- [x] Crossfade repeat: ping-pong (A→B→A→B), `repeat_count` counts half-cycles
- [x] Transition on mode/color/brightness change: `transition_ms` parameter on every setter (0 = instant)
- [x] Transition behavior: linear ramp from current `output_level` to new mode's entry level; abandoned immediately if a new setter is called during it
- [x] RGB transition: per-channel interpolation — functionally a short crossfade before the new mode starts
- [x] Crossfade interpolation: linear per-channel, integer arithmetic with `int32_t` intermediates

- [x] `led_update()` return value: `LedStatus` — `output_level` is read from `state->output_level`; struct is the single source of truth, shareable across modules via pointer with no copy
- [x] Pulse interpolation: linear only — correct at any call rate, no stepped approximation
- [x] Pattern steps: hard cuts only — no per-step fade (also enforced structurally: `LedPatternStep` has no `fade_ms` field)
- [x] `led_reset()` / `rgb_led_reset()`: zero ALL fields — equivalent to `memset(state, 0, sizeof(*state))`; fully clean slate
- [x] Config validation: both — `static_assert` on ROM-constant fields at compile time; runtime `LED_ERR_INVALID_CONFIG` returned from setters for dynamic/range params

---

## Next Steps

1. ⬜ Define functional requirements (`requirements/functional_requirements.md`) — single-channel + RGB + transitions
2. ⬜ Define non-functional requirements (`requirements/non_functional_requirements.md`)
3. ⬜ Design state machine (`architecture/state_machine.md`) — TRANSITION sub-state, ping-pong crossfade, RGB coordinator
4. ⬜ Finalize data structures and API (`architecture/data_structures.md`, `architecture/api_design.md`)
5. ⬜ Write `tests/CMakeLists.txt`, stub `test_led_driver.cpp` and `test_rgb_led_driver.cpp`
6. ⬜ TDD groups 1–15: single-channel implementation (DIGITAL and PWM paths, transitions)
7. ⬜ TDD groups 16–25: RGB layer implementation (ping-pong, RGB transitions)
8. ⬜ Static analysis and size verification (`sizeof` assertions in test build)
9. ⬜ Integration test on STM32 target (RGB crossfade ping-pong on PW_LEDR/G/B via LPTIM)

**Future — after `led_driver` is complete:**

10. ⬜ Define application conditions and priority table per LED (`led_status` module)
11. ⬜ Implement `led_status.h` / `led_status.c` arbitration layer
12. ⬜ Integration test: condition preemption, condition stack restore on clear
