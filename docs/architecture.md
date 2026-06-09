# Architecture

The firmware is organised as classic layers. Each arrow means *"depends on /
calls down into"* — the layer above is allowed to use the one below, never the
reverse.

```mermaid
flowchart TD
    UI["LVGL UI<br/>(EEZ-generated: screens.c, images/, fonts/, styles.c)"]
    UIB["UI Binding Layer<br/>app_ui_binding · ui_theme · ui_topbar_clock · ui_main_buttons · settingsmenu · languages"]
    APP["Application Layer<br/>app_context (state) · app_process (FSM) · app_alarm_log"]
    SVC["Service Layer (FreeRTOS tasks)<br/>svc_audio · svc_led · svc_power_state · svc_temperature_monitor · svc_time_monitor"]
    DRV["Driver Abstraction Layer<br/>led_driver · drv_temperature · temperature_acq/heater · drv_time · sound_types"]
    BSP["Board Support Package<br/>bsp_led · bsp_time"]
    HAL["STM32 HAL / Middleware<br/>Core/Src/*.c · Middlewares/FreeRTOS · LVGL · lvgl_port"]
    HW["Hardware<br/>STM32U5G9ZJ · LTDC+GT911 display · MAX98360 · RGB/status LEDs · ADC · buzzer · RTC"]

    UI  --> UIB
    UIB --> APP
    APP --> SVC
    SVC --> DRV
    DRV --> BSP
    BSP --> HAL
    HAL --> HW
```

## What lives in each layer

### Hardware
STM32U5G9ZJTxQ (Cortex-M33). On-board: 800×480 RGB565 display via **LTDC**,
**GT911** capacitive touch over **I2C2**, **MAX98360** I2S amp on **SAI1**, RGB
power-button LED and six status LEDs, display backlight, two ADC temperature
channels, **TIM16** buzzer, and the **RTC**. No firmware logic here.

### STM32 HAL / Middleware
CubeMX-generated peripheral init in `Core/Src/` (`adc.c`, `ltdc.c`, `sai.c`,
`lptim.c`, `rtc.c`, `tim.c`, …), the FreeRTOS kernel + CMSIS-RTOS2 wrapper in
`Middlewares/`, LVGL itself, and the `Application/Core/Src/lvgl_port.c` glue that
binds LVGL's draw buffers to the LTDC framebuffers. **Do not hand-edit generated
files** outside `USER CODE` blocks — they are clobbered on `.ioc` regen.

### Board Support Package — `Drivers/led/bsp_led.*`, `Drivers/time/bsp_time.*`
Turns abstract driver requests into concrete board wiring: LED IDs → GPIO/LPTIM
channels, RTC access. The BSP is the **only** custom layer that touches HAL
peripheral handles.

Representative API (`bsp_led.h`):
```c
void      BspLed_Init(void);
void      BspLed_Tick(uint32_t now_ms);          /* engine step, one task only */
LedStatus BspLed_SetBacklight(uint8_t pct, uint32_t transition_ms);
LedStatus BspRgb_SetColor(RgbColor c, uint8_t intensity_pct, uint32_t transition_ms);
```

### Driver Abstraction Layer — `Drivers/`
Hardware-shaped but board-agnostic engines:
- `led/led_driver.*` — time-based LED engine (blink, pulse, crossfade, fades).
- `temperature/drv_temperature.*` + `temperature_acq.c` + `temperature_heater.c`
  — ADC → °C conversion (PT1000 network), averaging, alarms, heater control.
- `time/drv_time.*` — RTC abstraction.
- `sound/sound_types.h` — audio status/format types shared with the service.

Drivers own their state and expose getters/setters; they never include LVGL or
reach into application screens.

### Service Layer — `Services/`
One FreeRTOS task per concern, each started from `MX_FREERTOS_Init()`:
| Service | Responsibility |
|---|---|
| `svc_led` | Calls `BspLed_Tick()` on a fixed cadence so the LED engine advances |
| `svc_audio` | Command queue → SAI1 circular DMA playback of flash PCM |
| `svc_power_state` | Power-button FSM (OFF→STARTING→ON→SHUTTING_DOWN), boot/shutdown audio + RGB + overlay gating |
| `svc_temperature_monitor` | Polls ADC1/ADC4, posts `SvcTemperature_Reading_t` to a queue |
| `svc_time_monitor` | RTC tick, caches epoch + battery mV |

Cross-task data uses CMSIS-RTOS message queues; LED setters are direct (no
queue, just pointer arithmetic on caller-owned state).

### Application Layer — `Application/ui/app_*`
The demo's "business logic", all running on `lvglTask`:
- `app_context.*` — **single source of truth**. Process state, temperature
  setpoint/limits, sensor status, selected mode, language, RGB target. Pure
  state, no hardware.
- `app_process.*` — the process state machine
  (`STOPPED/STARTING/RUNNING/WARNING/ALARM`). Drains the temperature queue,
  evaluates limits, commands the RGB LED by state, raises alarm-log entries.
- `app_alarm_log.*` — 32-entry ring buffer of timestamped events.

### UI Binding Layer — `Application/ui/`
The only place state crosses into widgets:
- `app_ui_binding.c` (`AppUi_PushToWidgets`) — pushes a coherent `app_context`
  snapshot into EEZ widgets / `vars.c` setters once per frame.
- `ui_theme.*` — light/dark theming (swaps `_d`/`_l` image assets, repaints).
- `languages.*` — runtime language switch (EN/PT/ES/RU/DE) via `Languages_Translate()`.
- `ui_topbar_clock.*`, `ui_main_buttons.*`, `settingsmenu.*` — hand-written glue
  re-applied after each EEZ `ui_init()` (which is regenerated).

### LVGL UI — `Application/ui/` (generated)
EEZ Studio export: `screens.c/.h`, `vars.c/.h`, `actions.c`, `styles.c`,
`images/`, `fonts/`. Regenerated from `EmbarcadosUI.eez-project`; treated as
read-only by hand. User input enters the system through `actions.c` callbacks,
which call into `app_process.*`.

See [dependencies.md](dependencies.md) for the rules that keep these layers
from leaking into each other.
