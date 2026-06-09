# FreeRTOS Task Model

FreeRTOS 10.4.6 via CMSIS-RTOS v2. Heap_4, 1 kHz tick. Tasks are created in
`MX_FREERTOS_Init()` (`Core/Src/app_freertos.c`); each `Svc*_Start()` spawns its
own task internally.

## Tasks (as built — verified against source)

| Task | Created in | Priority | Stack | Role |
|---|---|---|---|---|
| `lvglTask` | `app_freertos.c` | AboveNormal | 26384 w (~103 KB) | Owns **all** LVGL. Runs `ui_init`, then the per-frame loop (`AppProcess_Tick` → `ui_tick` → `AppUi_PushToWidgets` → `lv_timer_handler`) |
| `SvcPowerState` | `svc_power_state.c` | AboveNormal | 1536 B | Power-button FSM; boot/shutdown audio + RGB + input gating |
| `audioTask` | `svc_audio.c` | Normal | 512 w (2 KB) | Drains audio command queue → SAI1 circular DMA |
| `tempMonTask` | `svc_temperature_monitor.c` | Normal | 256 w (1 KB) | Polls ADC1/ADC4, posts readings to its queue |
| `defaultTask` | `app_freertos.c` | Normal | 128 w (512 B) | Idle (`osDelay(10)`) |
| `ledTask` | `svc_led.c` | Low | 256 w (1 KB) | Calls `BspLed_Tick()` so the LED engine advances |
| `timeMonTask` | `svc_time_monitor.c` | Low | 256 w (1 KB) | RTC tick; caches epoch + battery mV |

> The root `.claude/CLAUDE.md` table is slightly out of date: `timeMonTask` runs
> at **Low** (not Normal) and `SvcPowerState` was not listed there. The numbers
> above were read directly from the `osThreadAttr_t` definitions.

## Topology and message passing

```mermaid
flowchart TD
    subgraph ISR["Interrupts"]
        PWBTN["PW_SW EXTI"]
        SAIDMA["SAI1 DMA done"]
    end

    LVGL["lvglTask<br/>(GUI owner)"]
    PWR["SvcPowerState"]
    AUDIO["audioTask"]
    TEMP["tempMonTask"]
    TIME["timeMonTask"]
    LED["ledTask"]
    DEF["defaultTask"]

    TEMP -->|"reading queue<br/>SvcTemperature_Reading_t"| LVGL
    AUDIO -.->|"command queue"| AUDIO
    PWR -->|"AppProcess feedback<br/>(beep / RGB)"| AUDIO
    PWBTN -->|"NotifyButtonFromISR"| PWR
    SAIDMA -.->|"DMA half/complete"| AUDIO
    LVGL -->|"SvcAudio_PlayFlash()"| AUDIO
    LVGL -->|"BspLed_* setters (no queue)"| LED
    PWR -->|"SvcPowerState_UiTick / overlay"| LVGL
    TIME -->|"cached epoch (getter)"| LVGL
```

### Communication mechanisms used
- **Message queue** — temperature readings (`SvcTemperatureMonitor_GetQueue`),
  audio commands (internal to `svc_audio`). The only producer→consumer hand-off
  that crosses tasks for app state.
- **ISR notify** — `SvcPowerState_NotifyButtonFromISR()` from the PW_SW EXTI.
- **Direct setters (shared state, no queue)** — `BspLed_*` calls mutate
  caller-owned `LedState`; `ledTask` is the only writer of hardware via
  `BspLed_Tick()`. Safe because setters are plain pointer/arithmetic and the
  engine reads a coherent snapshot each tick.
- **Cached getters** — `SVC_Time_GetCachedEpoch()` (mutex-protected cache in
  `svc_time_monitor`).

## Concurrency rules in force

- **Only `lvglTask` calls LVGL.** Other tasks influence the UI by posting to a
  queue or setting `app_context`, never by touching widgets.
- **`FromISR` APIs require NVIC priority ≥ 5.** The JPEG ISR (prio 7) is above
  the FreeRTOS ceiling and makes **no** FreeRTOS calls.
- **HAL timebase is TIM6**, SysTick belongs to FreeRTOS — use `osDelay` /
  `HAL_Delay`, never SysTick directly.
- Watch for priority inversion if you add mutexes/semaphores between the
  AboveNormal GUI/power tasks and the Low LED/time tasks.
