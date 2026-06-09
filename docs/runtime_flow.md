# Runtime Flow

Two flows dominate the demo: **user input** (touch → action → state change) and
**sensor input** (ADC → queue → state machine → UI). Both converge on
`lvglTask`, which is the single owner of all LVGL calls.

## User input: pressing Start/Stop or ±setpoint

```mermaid
sequenceDiagram
    participant U as User (touch)
    participant TP as GT911 / I2C2
    participant LV as LVGL (lvglTask)
    participant ACT as actions.c (EEZ)
    participant PROC as app_process
    participant CTX as app_context
    participant SVC as svc_audio / bsp_led
    participant BIND as app_ui_binding

    U->>TP: tap button
    TP->>LV: touch point (lv_indev)
    LV->>ACT: widget event callback
    ACT->>PROC: AppProcess_Start() / _IncTemperatureSetpoint()
    PROC->>CTX: update state / setpoint
    PROC->>SVC: feedback beep + RGB-by-state
    Note over LV: next frame
    LV->>PROC: AppProcess_Tick()
    LV->>BIND: AppUi_PushToWidgets()
    BIND->>LV: write widget values (vars.c setters)
    LV->>LV: lv_timer_handler() → redraw
```

## Sensor input: temperature reading drives the FSM

```mermaid
flowchart LR
    ADC["ADC1 / ADC4"] --> TMON["svc_temperature_monitor task"]
    TMON -->|"SvcTemperature_Reading_t"| Q(["osMessageQueue"])
    Q --> TICK["AppProcess_Tick() on lvglTask"]
    TICK --> EVAL["evaluate limits → STOPPED/RUNNING/WARNING/ALARM"]
    EVAL --> CTX["app_context"]
    EVAL --> RGB["bsp_led: RGB by state"]
    EVAL --> LOG["app_alarm_log: push on transition"]
    CTX --> PUSH["AppUi_PushToWidgets()"]
    PUSH --> LVGL["lv_timer_handler() → LTDC redraw"]
```

## The `lvglTask` frame loop (`Core/Src/app_freertos.c`)

Every frame runs, in order:

```text
AppProcess_Tick()          drain sensor queue, run FSM, drive RGB (pure state)
ui_tick()                  EEZ-generated per-frame hook
UiTopbarClock_Tick()       refresh the top-bar clock from the RTC cache
AppUi_PushToWidgets()      push app_context snapshot into widgets  (kept last so
                           the EEZ tick can't repaint stale vars over live data)
SvcPowerState_UiTick()     advance power overlay / input gating
lv_timer_handler()         LVGL renders; returns ms until next due timer
Lvgl_CleanFramebuffersDCache()   clean DCACHE so LTDC sees fresh pixels
SvcPowerState_OnFramePresented()
osDelay(sleep_ms)          yield until LVGL's next deadline
```

### Key ordering guarantees
- **`AppUi_PushToWidgets()` runs after `ui_tick()`** so app-owned values are the
  last writers before render — otherwise the EEZ tick paints blank/stale vars
  over live readings.
- **DCACHE is cleaned after every frame** before the LTDC DMA reads the
  framebuffer (DCACHE1/2 are active; see [porting_notes.md](porting_notes.md)).
- **Touch input is gated by `svc_power_state`** until the user presses the power
  button — the device boots parked in `OFF` with a breathing green RGB LED.

## Power-button path (ISR → FSM)

```mermaid
flowchart LR
    BTN["PW_SW EXTI"] -->|"SvcPowerState_NotifyButtonFromISR()"| PWR["svc_power_state task"]
    PWR --> MODE["OFF → STARTING → ON → SHUTTING_DOWN"]
    MODE --> AUD["svc_audio: boot/shutdown chime"]
    MODE --> RGB["bsp_led: RGB + backlight"]
    MODE --> GATE["SvcPowerState_IsInputEnabled() gates touch"]
```

`SvcPowerState_NotifyButtonFromISR()` is ISR-safe (NVIC priority ≥ 5, per the
FreeRTOS-from-ISR rule). The heavy work happens on the service task, not in the
ISR.
