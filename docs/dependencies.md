# Module Dependencies

The arrows below show **allowed** dependencies. Anything not drawn is forbidden
— in particular, nothing flows *up* and the generated UI never reaches *down*
past the binding layer.

```mermaid
flowchart LR
    subgraph GEN["Generated UI (read-only)"]
        SCREENS["screens.c / vars.c / actions.c / styles.c"]
    end
    subgraph BIND["UI Binding"]
        BINDING["app_ui_binding"]
        THEME["ui_theme"]
        LANG["languages"]
        GLUE["ui_topbar_clock / ui_main_buttons / settingsmenu"]
    end
    subgraph APP["Application"]
        CTX["app_context"]
        PROC["app_process"]
        ALARM["app_alarm_log"]
    end
    subgraph SVC["Services"]
        AUD["svc_audio"]
        LED["svc_led"]
        PWR["svc_power_state"]
        TEMP["svc_temperature_monitor"]
        TIME["svc_time_monitor"]
    end
    subgraph DRV["Drivers"]
        LEDDRV["led_driver"]
        TEMPDRV["drv_temperature"]
        TIMEDRV["drv_time"]
        SND["sound_types"]
    end
    subgraph BSP["BSP"]
        BSPLED["bsp_led"]
        BSPTIME["bsp_time"]
    end
    HAL["STM32 HAL / LVGL / FreeRTOS"]

    SCREENS -->|action callbacks| PROC
    BINDING --> CTX
    THEME --> SCREENS
    GLUE --> SCREENS
    PROC --> CTX
    PROC --> ALARM
    PROC --> AUD
    PROC --> TEMP
    PROC --> BSPLED
    BINDING --> LANG
    AUD --> SND
    LED --> BSPLED
    PWR --> BSPLED
    PWR --> AUD
    TEMP --> TEMPDRV
    TIME --> TIMEDRV
    LEDDRV --> BSPLED
    BSPLED --> HAL
    BSPTIME --> HAL
    TEMPDRV --> HAL
    TIMEDRV --> HAL
    AUD --> HAL
```

## Rules (and why)

1. **Application may depend on services, drivers (via BSP), and app state.**
   `app_process` is the integrator — it is the one module allowed to talk to
   `svc_*`, `app_context`, `app_alarm_log`, and `bsp_led` together.

2. **Services may depend on drivers/BSP, not on the application.**
   A service must never `#include` `app_context.h` / `app_process.h`. State
   reaches the app by being *posted to a queue* (e.g.
   `SvcTemperatureMonitor_GetQueue()`), which `app_process` drains. This keeps
   services reusable and prevents a service task from racing app state.

3. **Drivers may depend on BSP; BSP may depend on HAL.**
   `led_driver` runs the engine on state owned via `bsp_led`; `bsp_led` is the
   only place that programs LPTIM/GPIO. Same shape for temperature/time.

4. **UI bindings may depend on LVGL, app state, and app event entry points.**
   `app_ui_binding` reads an `app_context` snapshot and writes widgets. `ui_theme`
   and the glue modules manipulate EEZ objects but hold no business logic.

5. **Generated UI may only call *down* into application event entry points.**
   `actions.c` callbacks call `AppProcess_Start/Stop`, `AppProcess_Inc/Dec…`,
   etc. They must not touch services, drivers, or BSP directly.

6. **No service or driver includes LVGL headers.** Verified by inspection — the
   GUI is reached only through the binding layer, only from `lvglTask`.

## Quick conformance checklist

- [ ] No `#include "lvgl` in `Services/` or `Drivers/`.
- [ ] No `#include "app_context.h"`/`app_process.h` in `Services/`.
- [ ] `actions.c` calls only `AppProcess_*` / `AppContext_*` (no `Svc*`/`Bsp*`).
- [ ] All HAL handle access (`h*` globals) is confined to BSP and `Core/Src`.
- [ ] Cross-task data uses a CMSIS-RTOS queue, not a shared global.
