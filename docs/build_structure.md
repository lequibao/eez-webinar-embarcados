# Build Structure

Annotated tree of the repository as it exists today. Only the directories that
matter for understanding the build are expanded; vendored HAL/CMSIS trees are
collapsed.

```text
demo-embarcados/
├── EMBARCADOS.ioc                 CubeMX project (peripherals, pins, clocks, NVIC)
├── STM32U5G9xx_FLASH.ld           Linker script (framebuffers, heap, sections)
├── EmbarcadosUI.eez-project       EEZ Studio UI project (UTF-8, NO BOM — see porting_notes)
├── readme.md  changelog.txt       Project overview + history
│
├── Core/                          CubeMX-generated HAL layer
│   ├── Inc/                       HAL config headers, FreeRTOSConfig.h
│   └── Src/
│       ├── main.c                 HW init + scheduler start         (USER CODE blocks)
│       ├── app_freertos.c         Task creation + lvglTask body     (USER CODE blocks)
│       ├── adc.c rtc.c sai.c ltdc.c lptim.c tim.c i2c.c gpio.c ...  peripheral init
│       ├── dcache.c dma2d.c gpu2d.c jpeg.c crc.c icache.c           accelerators
│       └── stm32u5xx_it.c         ISRs
│
├── Application/                   Hand-written code outside CubeMX regen
│   ├── Core/
│   │   ├── Inc/  lvgl_port.h, lv_conf.h
│   │   └── Src/  lvgl_port.c, syscalls.c, sysmem.c
│   └── ui/                        EEZ Studio LVGL export + handwritten glue
│       ├── screens.c/.h vars.c/.h actions.c styles.c images.c       (EEZ-GENERATED)
│       ├── app_context.*          runtime state — single source of truth
│       ├── app_process.*          process FSM + business logic
│       ├── app_alarm_log.*        event ring buffer (32 entries)
│       ├── app_ui_binding.*       state → widgets (once per frame)
│       ├── ui_theme.*             light/dark theming
│       ├── ui_topbar_clock.* ui_main_buttons.* settingsmenu.*       post-regen glue
│       ├── languages.*            i18n (EN/PT/ES/RU/DE)
│       ├── audio/                 feedback PCM headers + ui_audio.*
│       ├── images/                EEZ image C arrays (ui_image_*.c)
│       └── fonts/                 EEZ font C arrays (ui_font_*.c)
│
├── Services/                      FreeRTOS service tasks (one per concern)
│   ├── svc_audio.*  svc_led.*  svc_power_state.*
│   └── svc_temperature_monitor.*  svc_time_monitor.*
│
├── Drivers/
│   ├── led/                       bsp_led.*  +  led_driver.*
│   ├── temperature/               drv_temperature.*  temperature_acq.c  temperature_heater.c
│   ├── time/                      bsp_time.*  drv_time.*
│   ├── sound/                     sound_types.h
│   ├── STM32U5xx_HAL_Driver/      vendored HAL
│   ├── BSP/                       ST board support (display/touch)
│   └── CMSIS/                     CMSIS core + DSP
│
├── Middlewares/                   FreeRTOS kernel + CMSIS-RTOS2 wrapper + LVGL
├── DisplayUI/                     EEZ source artwork (bgd.png, bgl.png, …)
├── tools/                         helper scripts (e.g. PCM → C header converter)
├── docs/                          ← this documentation set
└── Debug/                         build output (generated)
```

## Build / regen entry points

```mermaid
flowchart LR
    IOC["EMBARCADOS.ioc"] -->|CubeMX generate| CORE["Core/Src/*.c<br/>(USER CODE preserved)"]
    EEZ["EmbarcadosUI.eez-project"] -->|EEZ Studio build| UIGEN["Application/ui/screens.c, vars.c,<br/>images/, fonts/ (clobbered)"]
    CORE --> CUBEIDE["STM32CubeIDE build"]
    UIGEN --> CUBEIDE
    SRC["Services/ · Drivers/ · Application/ui/app_*"] --> CUBEIDE
    CUBEIDE --> ELF["Debug/EMBARCADOS.elf → flash via ST-LINK"]
```

- **CubeMX regen** rewrites `Core/Src/*.c` but preserves `/* USER CODE */`
  blocks. The `.ioc` itself is committed and changes show up in diffs.
- **EEZ Studio build** rewrites the generated UI files wholesale. Hand-written
  UI behaviour therefore lives in the separate `app_*` / `ui_*` modules, which
  are re-applied from `lvglTask` after `ui_init()`.
- Everything else (`Services/`, custom `Drivers/`, `Application/ui/app_*`) is
  fully hand-owned and never regenerated.

See [porting_notes.md](porting_notes.md) for how to build and how to swap in real
vs. mock hardware behaviour.
