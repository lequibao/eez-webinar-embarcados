# PWM MOSFET Driver Module Development Project

## Project Overview

Development of a production-grade, hardware-agnostic PWM output-control module for driving
N-channel MOSFETs (STN3NF06L) from 0 to 24 V on an STM32-based embedded system.
The module is implemented in **C only**, following the same design philosophy as the LED driver
module: stateless algorithm, caller-owned state, compile-time configuration, no dynamic memory,
fully reentrant.

The driver controls any number of PWM outputs, each backed by an STM32 TIM peripheral channel.
The hardware mapping (timer instance, channel, and polarity) is entirely defined in a **ROM
configuration table** populated from the STM32CubeMX `.ioc` pin assignment. The driver itself
has zero knowledge of STM32 HAL internals — it calls a thin HAL shim provided by the caller.

---

## Target Hardware

### MOSFET: STN3NF06L (STMicroelectronics STripFET™ II, SOT-223)

| Parameter | Value |
|---|---|
| V_DS max | 60 V |
| V_GS max | ±16 V |
| I_D (continuous, 25 °C) | 4 A |
| R_DS(on) max (V_GS = 10 V) | 0.10 Ω |
| Total gate charge Q_g (typ) | 7 nC |
| Turn-on delay t_d(on) | 9 ns |
| Rise time t_r | 25 ns |
| Turn-off delay t_d(off) | 20 ns |
| Fall time t_f | 10 ns |
| Input capacitance C_iss | 340 pF |
| V_GS(th) | 1–2.8 V |

### PWM Frequency Selection

The STN3NF06L total worst-case switching transition time is approximately
`t_d(on) + t_r + t_d(off) + t_f = 64 ns`, giving a theoretical maximum switching frequency
well into the MHz range. However, for output power control (not DC-DC conversion) the
optimal frequency trades off:

- **Audible noise**: must be above 20 kHz (human hearing threshold)
- **Switching losses**: lower is better; each cycle dissipates `P_sw ∝ Q_g × V_GS × f`
- **EMI / filtering**: lower frequency needs less aggressive filtering
- **MCU timer resolution**: higher frequency reduces duty-cycle resolution at fixed timer clock

**Selected PWM frequency: 20 kHz**

Rationale:
- Sits just above the audible range, eliminating switching whine from inductors and transformers.
- With Q_g = 7 nC and a typical 10 V gate drive, switching loss per MOSFET at 20 kHz is
  negligible compared to conduction losses at the target current levels.
- One 20 kHz period = 50 µs. With a 64 MHz MCU timer clock and a 16-bit prescaler,
  an ARR (auto-reload) value of 3199 gives exactly 20 kHz with 3200 counts of resolution
  (≈ 0.031% duty step), far exceeding the 1% step required by the 0–100% API.
- Well below the 64 ns worst-case transition time, so the MOSFET is always fully on or
  fully off during the switching edges — clean operation with no partial-conduction losses.

Gate drive requirement: the STM32 GPIO can source/sink up to 25 mA, sufficient to drive
Q_g = 7 nC in approximately 280 ns (well within the 50 µs period). No external gate driver
IC is required for this device at 20 kHz.

### Platform
- **Primary Target**: STM32 (Cortex-M) — hardware-agnostic at module level
- **HAL Layer**: Thin caller-supplied shim (`pwm_hal.h`) abstracts `TIM_HandleTypeDef` and
  `HAL_TIM_PWM_*` calls; the driver never includes `stm32*.h` directly
- **Development / Testing**: Host-based (x86 Linux/Windows), GCC, CppUTest
- **Portability**: No HAL, no CMSIS, no platform headers inside the module

---

## Language and Standards

| Language | Coding Standard | Test Framework |
|---|---|---|
| C | Google C++ Style Guide (C subset) | CppUTest |

---

## Module Responsibilities

The module owns the **logical state** of each PWM output (enabled/disabled, target duty cycle,
current duty cycle). It converts a 0–100% intensity request into a timer compare value and
writes it to hardware through the caller-supplied HAL shim.

The caller is responsible for:
- Populating `kPwmOutputTable[]` at compile time from `.ioc` pin assignments
- Providing the HAL shim implementation (`pwm_hal.c`)
- Starting TIM PWM channels before calling `pwm_output_enable()`
- Calling `pwm_output_update()` at regular intervals if soft ramping is used

The module does **not**:
- Configure TIM peripherals or GPIO alternate functions
- Allocate memory dynamically
- Hold any global or static mutable state

---

## Features

| Feature | Included |
|---|---|
| Enable output (start PWM, set duty cycle to stored level) | ✅ |
| Disable output (force duty to 0, stop driving MOSFET) | ✅ |
| Set output intensity (0–100%, integer resolution) | ✅ |
| Get current output intensity (last requested %) | ✅ |
| Get current output state (enabled / disabled) | ✅ |
| Multiple independent outputs (caller manages instances) | ✅ |
| Output configuration via compile-time ROM table (timer + channel per output) | ✅ |
| Active-high / active-low polarity per output | ✅ |
| Max intensity ceiling per output (hardware safety limit) | ✅ |
| Runtime reconfiguration (intensity change while enabled) | ✅ |
| Soft ramp on intensity change (optional, configurable ramp rate) | ✅ |
| TIM peripheral abstraction (HAL shim, no direct register access) | ✅ (shim) |
| Soft-start on enable (ramp from 0 to target over configurable time) | ✅ |
| Fault / overcurrent detection | ❌ (out of scope — caller's responsibility) |
| Current sensing or closed-loop control | ❌ (out of scope) |
| Frequency reconfiguration at runtime | ❌ (fixed at 20 kHz, set in TIM init) |

---

## API Design

### Naming Conventions

All public symbols use the `pwm_output_` prefix for functions and `PwmOutput` for types.
Internal helpers are `static` and use no prefix. The configuration table is `kPwmOutputTable`
(k = compile-time ROM constant).

---

### Data Types

#### PwmOutputId (enum — application-defined, provided by caller)

The caller defines an enum that indexes into `kPwmOutputTable`. The driver uses this as an
array index. The last entry must be `PWM_OUTPUT_COUNT`.

```c
/* Example — defined in pwm_output_config.h by the application, not by the driver */
typedef enum {
    PWM_OUTPUT_HEATER   = 0,
    PWM_OUTPUT_FAN      = 1,
    PWM_OUTPUT_VALVE    = 2,
    PWM_OUTPUT_COUNT          /* Must be last — used as table size */
} PwmOutputId;
```

#### PwmOutputConfig (ROM, per output, populated from .ioc)

```c
/*
 * Compile-time descriptor for one PWM output.
 * Populated by the caller from the STM32CubeMX .ioc pin assignment.
 * Stored in ROM; never modified at runtime.
 */
typedef struct {
    void*    timer_handle;        /* TIM_HandleTypeDef* cast to void* — HAL shim resolves type */
    uint32_t channel;             /* HAL TIM_CHANNEL_x constant (e.g. TIM_CHANNEL_1) */
    uint32_t timer_period;        /* ARR value configured in CubeMX (e.g. 3199 for 20 kHz @ 64 MHz) */
    uint8_t  active_high;         /* 1 = PWM high drives MOSFET on, 0 = inverted polarity */
    uint8_t  max_intensity_pct;   /* Hardware ceiling 0–100; requests above this are clamped */
    char     label[16];           /* Human-readable name for debug/logging (e.g. "HEATER") */
} PwmOutputConfig;
```

**Populated from STM32U5G9J-FREERTOS.ioc:**

Pin assignments extracted and config table generated — see `pwm_output_config.h` / `pwm_output_config.c`.

| ID | Label | Pin | Timer | Channel | active_high | Notes |
|---|---|---|---|---|---|---|
| `PWM_OUTPUT_VALVE_1` | VALVE_OUT_1 | PC6 | TIM3 | CH1 | 1 | Standard output |
| `PWM_OUTPUT_VALVE_2` | VALVE_OUT_2 | PC7 | TIM3 | CH2 | 1 | Standard output |
| `PWM_OUTPUT_VALVE_3` | VALVE_OUT_3 | PC8 | TIM3 | CH3 | 1 | Standard output |
| `PWM_OUTPUT_VALVE_4` | VALVE_OUT_4 | PC9 | TIM3 | CH4 | 1 | Standard output |
| `PWM_OUTPUT_VALVE_5` | VALVE_OUT_5 | PA8 | TIM1 | CH1 | 1 | Standard output |
| `PWM_OUTPUT_VALVE_6` | VALVE_OUT_6 | PA9 | TIM1 | CH2 | 1 | Standard output |
| `PWM_OUTPUT_MOTOR_X` | MOTOR_X | PD14 | TIM4 | CH3 | 1 | Standard output |
| `PWM_OUTPUT_MOTOR_Y` | MOTOR_Y | PH15 | TIM8 | **CH3N** | **0** | **Complementary output — see note** |

> **MOTOR_Y complementary channel (TIM8 CH3N):**
> PH15 is wired to TIM8 channel 3 **complementary** output (CH3N), an advanced-timer feature
> not present on TIM1–TIM5. The HAL start/stop calls differ:
> `HAL_TIMEx_PWMN_Start()` / `HAL_TIMEx_PWMN_Stop()` instead of `HAL_TIM_PWM_Start()`.
> The HAL shim (`pwm_hal.c`) must detect this and dispatch accordingly.
> The complementary output is active-low by hardware convention, so `active_high = 0` is set —
> the driver's inverted compare formula corrects for this, giving the same 0–100 % semantics
> as every other output.

#### PwmOutputState (RAM, caller-owned, one per output)

```c
/*
 * Runtime state for one PWM output.
 * Zero-initialized state is valid and represents: disabled, 0% intensity.
 * The caller owns and allocates this struct (static allocation, no heap).
 */
typedef struct {
    uint8_t  enabled;             /* 1 = output is active, 0 = output is disabled (duty = 0) */
    uint8_t  intensity_pct;       /* Last requested intensity, 0–100 (clamped to max_intensity_pct) */
    uint8_t  current_pct;         /* Current applied intensity (may differ during ramp) */
    uint8_t  ramp_active;         /* 1 = soft ramp in progress */
    uint32_t ramp_start_ms;       /* Timestamp when current ramp began */
    uint32_t ramp_duration_ms;    /* Total ramp duration (0 = instant) */
    uint8_t  ramp_start_pct;      /* Intensity at ramp start */
    uint8_t  ramp_target_pct;     /* Intensity at ramp end */
} PwmOutputState;
/* sizeof(PwmOutputState) = 16 bytes */
```

#### PwmOutputStatus (return code)

```c
typedef enum {
    PWM_OUTPUT_OK                = 0,
    PWM_OUTPUT_ERR_NULL_PTR      = 1,  /* state or config pointer is NULL */
    PWM_OUTPUT_ERR_INVALID_ID    = 2,  /* id >= PWM_OUTPUT_COUNT */
    PWM_OUTPUT_ERR_INVALID_PARAM = 3,  /* intensity > 100 or other out-of-range argument */
    PWM_OUTPUT_ERR_HAL_FAULT     = 4,  /* underlying HAL call returned an error */
    PWM_OUTPUT_ERR_DISABLED      = 5,  /* operation not valid while output is disabled */
} PwmOutputStatus;
```

---

### Core Functions

#### pwm_output_enable

```c
/*
 * Enable the PWM output.
 * Starts the TIM PWM channel and applies the stored intensity_pct to the compare register.
 * If soft_start_ms > 0, the output ramps from 0% to intensity_pct over soft_start_ms
 * milliseconds on subsequent pwm_output_update() calls.
 * If soft_start_ms = 0, the stored intensity is applied immediately (hard start).
 *
 * Calling enable on an already-enabled output re-applies the current intensity (no-op on
 * hardware if intensity has not changed). A new soft_start_ms is ignored in this case.
 *
 * Returns: PWM_OUTPUT_OK on success, error code otherwise.
 */
PwmOutputStatus pwm_output_enable(
    PwmOutputState*        state,
    const PwmOutputConfig* config,
    uint32_t               soft_start_ms,
    uint32_t               timestamp_ms
);
```

#### pwm_output_disable

```c
/*
 * Disable the PWM output.
 * Sets the compare register to 0 (or period+1 for inverted polarity), then stops the TIM
 * PWM channel. The MOSFET gate is driven to its off state.
 * The stored intensity_pct is preserved; a subsequent enable restores it.
 * Any in-progress ramp is cancelled.
 *
 * Returns: PWM_OUTPUT_OK on success, error code otherwise.
 */
PwmOutputStatus pwm_output_disable(
    PwmOutputState*        state,
    const PwmOutputConfig* config
);
```

#### pwm_output_set

```c
/*
 * Set the output intensity (0–100%).
 * The requested value is clamped to config->max_intensity_pct before storage.
 * If ramp_ms = 0: the compare register is updated immediately (hard cut).
 * If ramp_ms > 0: the intensity changes linearly from the current level to the new target
 *   over ramp_ms milliseconds on subsequent pwm_output_update() calls.
 * A new call to pwm_output_set() while a ramp is active abandons the ramp and starts a
 *   new one from the current intensity (state->current_pct) to the new target.
 * If the output is disabled, intensity_pct is stored but not applied to hardware until
 *   the next pwm_output_enable() call.
 *
 * Returns: PWM_OUTPUT_OK on success, error code otherwise.
 */
PwmOutputStatus pwm_output_set(
    PwmOutputState*        state,
    const PwmOutputConfig* config,
    uint8_t                intensity_pct,
    uint32_t               ramp_ms,
    uint32_t               timestamp_ms
);
```

#### pwm_output_update

```c
/*
 * Advance the soft ramp if one is in progress and write the updated compare value to hardware.
 * Must be called at a regular interval (e.g., every 10–20 ms) from a task or timer callback.
 * If no ramp is active, this function returns immediately with PWM_OUTPUT_OK (very fast path).
 * If the output is disabled, returns immediately without touching hardware.
 *
 * Ramp interpolation is linear:
 *   current_pct = start_pct + (target_pct - start_pct) × elapsed_ms / ramp_duration_ms
 * When elapsed_ms ≥ ramp_duration_ms, current_pct is set to target_pct and ramp_active = 0.
 * Timestamp rollover (uint32_t wraparound) is handled by unsigned subtraction.
 *
 * Returns: PWM_OUTPUT_OK on success, error code otherwise.
 */
PwmOutputStatus pwm_output_update(
    PwmOutputState*        state,
    const PwmOutputConfig* config,
    uint32_t               timestamp_ms
);
```

#### pwm_output_get_intensity

```c
/*
 * Return the last requested intensity (0–100%), i.e., state->intensity_pct.
 * This reflects the most recent pwm_output_set() call, clamped to max_intensity_pct.
 * During a ramp this is the TARGET intensity, not the instantaneous hardware value.
 * Use pwm_output_get_current_intensity() to read the live hardware value.
 *
 * Returns: intensity in [0, 100], or 0 if state is NULL.
 */
uint8_t pwm_output_get_intensity(const PwmOutputState* state);
```

#### pwm_output_get_current_intensity

```c
/*
 * Return the instantaneous applied intensity (state->current_pct).
 * During a ramp this reflects the actual duty cycle currently written to the compare register.
 * When no ramp is active, current_pct == intensity_pct.
 * If the output is disabled, returns 0 regardless of stored intensity.
 *
 * Returns: current applied intensity in [0, 100], or 0 if state is NULL.
 */
uint8_t pwm_output_get_current_intensity(const PwmOutputState* state);
```

#### pwm_output_get_state

```c
/*
 * Return the current enable/disable state of the output.
 *
 * Returns: 1 if the output is enabled, 0 if disabled or state is NULL.
 */
uint8_t pwm_output_get_state(const PwmOutputState* state);
```

#### pwm_output_reset

```c
/*
 * Immediately disable the output, clear all ramp state, and zero all fields.
 * Equivalent to pwm_output_disable() followed by memset(state, 0, sizeof(*state)).
 * Always immediate — no ramp, no transition.
 * Safe to call from a fault handler or watchdog callback.
 *
 * Returns: PWM_OUTPUT_OK on success, error code otherwise.
 */
PwmOutputStatus pwm_output_reset(
    PwmOutputState*        state,
    const PwmOutputConfig* config
);
```

---

### HAL Shim Interface (pwm_hal.h / pwm_hal.c)

The driver calls these three functions only. The caller implements them to wrap STM32 HAL.
This keeps the driver fully portable and host-testable without any STM32 headers.

```c
/*
 * Start generating PWM on the given timer/channel.
 * For standard channels:      wraps HAL_TIM_PWM_Start().
 * For complementary channels: wraps HAL_TIMEx_PWMN_Start().
 * The shim identifies complementary channels by checking active_high == 0 on
 * an advanced-timer handle (TIM1 or TIM8). Alternatively, a separate
 * `is_complementary` flag may be added to PwmOutputConfig if disambiguation
 * from other active-low standard outputs is needed.
 * Returns 0 on success, non-zero on HAL error.
 */
int pwm_hal_start(void* timer_handle, uint32_t channel, uint8_t is_complementary);

/*
 * Stop PWM generation on the given timer/channel.
 * For standard channels:      wraps HAL_TIM_PWM_Stop().
 * For complementary channels: wraps HAL_TIMEx_PWMN_Stop().
 * Returns 0 on success, non-zero on HAL error.
 */
int pwm_hal_stop(void* timer_handle, uint32_t channel, uint8_t is_complementary);

/*
 * Write a compare value to the timer capture/compare register.
 * compare_value is in timer ticks (0 to timer_period inclusive).
 * For both standard and complementary channels: wraps __HAL_TIM_SET_COMPARE().
 * The CCR register is shared between CHx and CHxN — no distinction needed here.
 * Returns 0 on success, non-zero on error.
 */
int pwm_hal_set_compare(void* timer_handle, uint32_t channel, uint32_t compare_value);
```

> **Complementary channel note (MOTOR_Y / TIM8 CH3N):**
> `HAL_TIM_PWM_Start()` on a complementary channel silently does nothing on STM32.
> You must call `HAL_TIMEx_PWMN_Start(&htim8, TIM_CHANNEL_3)` for PH15 to toggle.
> The `is_complementary` parameter in the shim enables the driver to pass this flag
> from the config table without needing to include any STM32 headers itself.

**Host test stub** (in `tests/pwm_hal_stub.c`):
The stub records calls and compare values for assertion in unit tests, without touching any
hardware. This allows the full driver logic including compare-value computation, ramp
interpolation, polarity inversion, and ceiling clamping to be tested on the host.

---

### Duty Cycle Computation

The driver converts `intensity_pct` (0–100) to a timer compare value as follows:

```
/* Active-high (MOSFET on when PWM high): */
compare = (intensity_pct × (timer_period + 1)) / 100

/* Active-low (inverted channel): */
compare = timer_period - (intensity_pct × (timer_period + 1)) / 100
```

Integer arithmetic only. Intermediate products use `uint32_t` to prevent overflow with
`timer_period = 3199` and `intensity_pct ≤ 100`:
`100 × 3200 = 320 000` — well within `uint32_t`.

At `timer_period = 3199` and 20 kHz, the duty-cycle step size is `1/3200 ≈ 0.031%`,
giving 3200 discrete levels for the 0–100% API range.

---

## Key Design Decisions

- [x] Language: C only
- [x] Test framework: CppUTest (consistent with LED driver module)
- [x] PWM frequency: 20 kHz (above audible range, well within STN3NF06L switching capability)
- [x] Configuration: compile-time ROM table (`kPwmOutputTable`), populated from `.ioc`
- [x] State: caller-owned `PwmOutputState`, zero heap, no global mutable state
- [x] HAL abstraction: thin `pwm_hal_*` shim; driver has no STM32 include dependencies
- [x] Polarity: per-output `active_high` flag; compare value computation inverted accordingly
- [x] Max intensity: per-output hardware ceiling; requests silently clamped, not rejected
- [x] Soft ramp: linear, time-based, driven by `pwm_output_update()` call; 0 ms = instant
- [x] Ramp interruption: new `pwm_output_set()` mid-ramp abandons ramp, starts new one from `current_pct`
- [x] Disable preserves intensity: `intensity_pct` kept; re-enable restores it
- [x] Soft-start on enable: optional; controlled by `soft_start_ms` parameter on `pwm_output_enable()`
- [x] `pwm_output_reset()`: zeroes all fields; safe from fault handlers; always immediate
- [x] Timestamp rollover: all elapsed-time calculations use unsigned subtraction (rollover-safe)
- [x] `pwm_output_update()` fast path: returns immediately if no ramp active and output unchanged
- [x] Duty resolution: 3200 steps at 20 kHz / 64 MHz (0.031% per step)
- [x] `get_intensity` vs `get_current_intensity`: `get_intensity` = target; `get_current_intensity` = live hardware value

---

## Data Structures Summary

| Struct | Location | Size |
|---|---|---|
| `PwmOutputConfig` | ROM (`.ioc`-derived table) | ≤ 32 bytes |
| `PwmOutputState` | RAM (caller-owned, static) | 16 bytes |

**Size targets:**
- `sizeof(PwmOutputState)` ≤ 20 bytes
- `sizeof(PwmOutputConfig)` ≤ 32 bytes

---

## File Layout

```
pwm_output/
├── inc/
│   ├── pwm_output.h          ← Public API, types, PwmOutputConfig, PwmOutputState
│   └── pwm_hal.h             ← HAL shim interface (3 functions)
├── src/
│   ├── pwm_output.c          ← Driver implementation
│   └── pwm_hal.c             ← STM32 HAL shim implementation (excluded from host build)
└── tests/
    ├── CMakeLists.txt         ← Standalone CppUTest build (no STM32 toolchain needed)
    ├── pwm_hal_stub.c         ← Host stub for pwm_hal_*; records calls for assertions
    └── test_pwm_output.cpp    ← All unit tests
```

The `pwm_output_config.h` / `pwm_output_config.c` files (containing `kPwmOutputTable` and the
`PwmOutputId` enum) live in the application layer, not inside the driver directory. The driver
includes only `pwm_output.h`; the application includes both.

---

## Non-Functional Requirements

| Criterion | Target |
|---|---|
| All unit tests pass on host | 100% |
| Branch coverage | 100% |
| `sizeof(PwmOutputState)` | ≤ 20 bytes |
| `sizeof(PwmOutputConfig)` | ≤ 32 bytes |
| Execution time per `pwm_output_update()` (no ramp active) | < 10 CPU cycles @ 64 MHz |
| Execution time per `pwm_output_update()` (ramp active) | < 80 CPU cycles @ 64 MHz |
| Zero dynamic memory allocation | Verified by cppcheck / nm |
| Zero global or static mutable state | Verified by code review |
| Builds with `-Wall -Wextra -Werror` | No warnings |
| Integrates into STM32CubeIDE without modification | `inc/` + `src/` only |
| PWM frequency | 20 kHz ± 0.1% (set by TIM ARR in CubeMX) |

---

## TIM Configuration Guidance (STM32CubeMX)

For a 64 MHz timer clock and 20 kHz PWM frequency:

```
Prescaler (PSC) = 0          → Timer clock = 64 MHz
Auto-Reload (ARR) = 3199     → PWM frequency = 64 000 000 / (0+1) / (3199+1) = 20 000 Hz
PWM Mode = PWM Mode 1        → Active-high by default
Pulse (CCR) = 0              → Start at 0% duty cycle
```

For an 80 MHz timer clock:
```
PSC = 0, ARR = 3999          → 80 000 000 / 4000 = 20 000 Hz
```

The `timer_period` field in `PwmOutputConfig` must match the ARR value configured in CubeMX.
If multiple outputs share the same TIM instance, all channels use the same ARR; only the
compare register (CCR) differs per channel. This is safe — all channels of the same TIM run
at the same frequency.

> **Provide your `.ioc` file** and the agent will extract the TIM/channel assignments and
> populate `kPwmOutputTable` automatically.

---

## Integration Example (Application Layer)

```c
/* app_pwm.c — integration example */
#include "pwm_output.h"
#include "pwm_output_config.h"   /* kPwmOutputTable, PwmOutputId */

/* One state object per output, statically allocated by the application */
static PwmOutputState s_pwm_states[PWM_OUTPUT_COUNT];

void app_pwm_init(void) {
    /* States are zero-initialized (BSS) — already valid for "disabled, 0%" */
}

void app_pwm_task(void) {
    uint32_t now = HAL_GetTick();   /* or equivalent FreeRTOS tick */
    for (int i = 0; i < PWM_OUTPUT_COUNT; i++) {
        pwm_output_update(&s_pwm_states[i], &kPwmOutputTable[i], now);
    }
}

void app_heater_set(uint8_t pct) {
    uint32_t now = HAL_GetTick();
    pwm_output_set(&s_pwm_states[PWM_OUTPUT_HEATER],
                   &kPwmOutputTable[PWM_OUTPUT_HEATER],
                   pct,
                   500,   /* 500 ms linear ramp */
                   now);
}
```

---

## Development Phases

### Phase 1: Configuration Gathering
- Developer provides `.ioc` file (or manually lists TIM/channel assignments)
- Agent populates `pwm_output_config.h` / `pwm_output_config.c` with `PwmOutputId` enum and
  `kPwmOutputTable[]`
- Verify: timer frequency matches 20 kHz, ARR values consistent

### Phase 2: Architecture and Design
Deliverables:
- `architecture/state_machine.md` — enable/disable/ramp state transitions
- `architecture/data_structures.md` — finalized struct layouts with size annotations
- `architecture/api_design.md` — complete function signatures with pre/post conditions

### Phase 3: Test-Driven Development (C + CppUTest)

**Test build** is a standalone CMake project in `tests/` that:
- Pulls in `../inc/pwm_output.h`, `../src/pwm_output.c`, and `tests/pwm_hal_stub.c`
- Links against CppUTest
- Runs on host (`./tests/build/pwm_output_tests`)

Test categories (implement in this order):

**`test_pwm_output.cpp`**

1. **Initialization tests** — zero-initialized state is valid; `get_state()` returns 0;
   `get_intensity()` returns 0; `get_current_intensity()` returns 0
2. **Enable tests** — `pwm_output_enable()` calls `pwm_hal_start()` once; compare register
   set to correct value for stored intensity; `get_state()` returns 1 after enable;
   re-enabling an already-enabled output does not call `pwm_hal_start()` again
3. **Disable tests** — `pwm_output_disable()` calls `pwm_hal_set_compare(0)` then
   `pwm_hal_stop()`; `get_state()` returns 0; `get_current_intensity()` returns 0;
   stored `intensity_pct` is preserved after disable
4. **Set intensity tests (instant, no ramp)** — `ramp_ms = 0`: compare register updated
   immediately; `get_intensity()` returns new value; `get_current_intensity()` equals
   `get_intensity()`; intensity clamped to `max_intensity_pct`; intensity > 100 returns
   `PWM_OUTPUT_ERR_INVALID_PARAM`
5. **Set intensity while disabled tests** — intensity stored, HAL write deferred; compare
   register not written until next `pwm_output_enable()` call
6. **Polarity tests** — `active_high = 0`: compare value = `period - computed_compare`;
   verify at 0%, 50%, 100% for both polarities
7. **Duty cycle computation tests** — verify compare = `(pct × (period+1)) / 100` for
   representative values; verify no overflow for `period = 3199`, `pct = 100`
8. **Ramp start tests** — `ramp_ms > 0`: compare not changed immediately;
   `get_current_intensity()` returns start value; `ramp_active = 1` in state
9. **Ramp progress tests** — `pwm_output_update()` at t=0, t=ramp_ms/2, t=ramp_ms: verify
   linear interpolation of compare value; verify `current_pct` matches formula;
   at `elapsed ≥ ramp_ms` verify `ramp_active = 0` and `current_pct == intensity_pct`
10. **Ramp interruption tests** — new `pwm_output_set()` mid-ramp abandons ramp; new ramp
    starts from `current_pct` at time of interruption, not from original start level
11. **Soft-start tests** — `pwm_output_enable(soft_start_ms > 0)`: output starts at 0%,
    ramps to `intensity_pct` over `soft_start_ms` on subsequent `pwm_output_update()` calls
12. **Update fast-path tests** — `pwm_output_update()` with no ramp active: HAL write not
    called; returns `PWM_OUTPUT_OK` immediately
13. **Reset tests** — `pwm_output_reset()`: disable called, all fields zeroed,
    HAL stop called; safe to call when already disabled
14. **Max intensity ceiling tests** — requests above `max_intensity_pct` silently clamped;
    clamped value stored in `intensity_pct`; `get_intensity()` returns clamped value
15. **Null pointer tests** — all public functions return `PWM_OUTPUT_ERR_NULL_PTR` for NULL
    `state` or `config`; no crash, no UB
16. **Timestamp rollover tests** — ramp crossing uint32_t wraparound completes correctly

Each test: **Arrange → Act → Assert**. No helper hides assertions.

### Phase 4: Implementation
Write `pwm_output.c` to satisfy each test group in order.
No production code written before a failing test requires it.

### Phase 5: Verification
- All tests pass on host
- Static analysis (cppcheck) clean
- Verify `sizeof(PwmOutputState) ≤ 20`, `sizeof(PwmOutputConfig) ≤ 32`
- Manual integration test on STM32 target: one output, 0%→50%→100%→disable, oscilloscope check

---

## Next Steps

1. ✅ Provide `.ioc` file → `pwm_output_config.h` / `pwm_output_config.c` generated
2. ⬜ Define functional requirements (`requirements/functional_requirements.md`)
3. ⬜ Define non-functional requirements (`requirements/non_functional_requirements.md`)
4. ⬜ Design state machine (`architecture/state_machine.md`) — enable/disable, ramp sub-state
5. ⬜ Finalize data structures and API (`architecture/data_structures.md`, `architecture/api_design.md`)
6. ⬜ Write `tests/CMakeLists.txt`, stub `tests/pwm_hal_stub.c`, stub `test_pwm_output.cpp`
7. ⬜ TDD groups 1–16: driver implementation
8. ⬜ Static analysis and size verification
9. ⬜ Integration test on STM32 target with oscilloscope verification at 20 kHz
