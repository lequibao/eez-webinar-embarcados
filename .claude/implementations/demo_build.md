# From LVGL STM32U5G9J-DK2 Port To Embarcados Demo

## Baseline

The starting point was the LVGL reference port for the STM32U5G9J-DK2 board:

https://github.com/lvgl/lv_port_stm32u5g9j-dk2

That upstream project provides the board-level STM32CubeIDE structure for the
DK2 discovery kit: `Core/`, `Drivers/`, an LVGL submodule, CubeMX project
metadata, DK2 launch files, linker scripts, LTDC display setup, capacitive
touch support, and the LVGL benchmark/demo orientation described by the
upstream README.

The current repository keeps the useful board bring-up pieces from that port,
then turns it into a presentation-focused embedded demo with an application
layer, generated EEZ/LVGL UI, FreeRTOS services, audio, LED/backlight control,
time, and sensor-style data.

## High-Level Change

The original port was mainly a graphics bring-up and LVGL performance sample.
This project became a complete demo firmware:

- CubeMX still owns peripheral initialization in `Core/`.
- Custom runtime code lives outside CubeMX-generated areas in `Application/`,
  `Services/`, `Drivers/led`, `Drivers/sound`, `Drivers/temperature`, and
  `Drivers/time`.
- The UI is no longer the stock LVGL demo; it is an EEZ Studio exported UI in
  `Application/ui/` backed by handwritten glue code.
- The scheduler is FreeRTOS/CMSIS-RTOS2, with one LVGL task and separate
  service tasks for the board features used by the demo.

## Project Identity And Metadata

The demo was re-identified around the Embarcados presentation while retaining
the DK2 hardware identity where it matters.

Key changes:

- Added the local project README describing the STM32U5G9J-DK2 embedded demo.
- Replaced the upstream `.ioc` workflow with `EMBARCADOS.ioc`.
- Kept the Eclipse project name and some DK2 launch metadata where it still
  refers to the physical board and CubeIDE target.
- Added project-owned implementation notes under `.claude/implementations/`.
- Added local tooling and assistant settings for the demo workspace.

## Directory Model

The upstream layout was extended into a layered model:

| Area | Purpose |
|---|---|
| `Core/` | CubeMX-generated HAL startup, peripheral init, ISR hooks, and FreeRTOS bootstrap. |
| `Application/Core/` | Handwritten LVGL port and LVGL configuration kept out of CubeMX regeneration paths. |
| `Application/ui/` | EEZ Studio LVGL export plus custom app/UI binding files. |
| `Services/` | FreeRTOS service tasks for audio, LEDs, power state, temperature, and time. |
| `Drivers/led` | Board LED/backlight inventory and reusable LED state engine. |
| `Drivers/sound` | Shared sound data types for PCM/buzzer-style audio descriptions. |
| `Drivers/temperature` | Temperature acquisition, filtering, alarm, and heater-style demo logic. |
| `Drivers/time` | RTC/date-time driver and VBAT helper. |
| `DisplayUI/` | Source UI/audio/image/font assets used while preparing generated UI assets. |
| `tools/` | Helper scripts, especially raw audio to C-header conversion. |

## RTOS Conversion

The current project uses FreeRTOS with the CMSIS-RTOS2 API.

Important changes:

- `Core/Src/main.c` initializes the configured peripherals, calls
  `osKernelInitialize()`, invokes `MX_FREERTOS_Init()`, and starts the kernel.
- `Core/Src/app_freertos.c` creates:
  - `defaultTask`, kept as a light idle task.
  - `lvglTask`, the main UI/application tick task.
  - service tasks started by `SvcLed_Start()`, `SvcAudio_Start()`,
    `SvcPowerState_Start()`, `SvcTemperatureMonitor_Start()`, and
    `SvcTimeMonitor_Start()`.
- `Application/Core/Inc/lv_conf.h` sets `LV_USE_OS` to `LV_OS_FREERTOS`.
- A small `osThreadDetach()` compatibility shim was added because the LVGL
  CMSIS-RTOS2 integration calls it, while the FreeRTOS wrapper does not provide
  a separate implementation.
- FreeRTOS hooks were added for idle, malloc failure, and stack overflow debug
  breakpoints.

## LVGL Port Changes

The LVGL port was moved into `Application/Core/Src/lvgl_port.c` and adapted to
the demo runtime.

Main changes:

- `lvgl_port_init()` initializes LVGL and binds `lv_tick_set_cb(HAL_GetTick)`.
- Full-size 800x480 RGB565 double buffering is used.
- Framebuffer addresses come from linker symbols:
  - `__ltdc_fb1_start__`
  - `__ltdc_fb2_start__`
- The active LTDC layer address is set before LVGL creates the ST LTDC direct
  display driver.
- `lv_st_ltdc_create_direct()` is used for direct framebuffer rendering.
- Touch input is registered as an LVGL pointer input device.
- The touch reader gates input through the power-state service so the UI can be
  visually alive while touch is disabled during OFF/boot/shutdown states.
- The EXTI callback handles both touch IRQ and the power button.

## Linker And Framebuffer Memory

The linker script was changed from the upstream reserved framebuffer approach
to named framebuffer sections.

Current behavior:

- `STM32U5G9xx_FLASH.ld` defines RAM regions and explicit framebuffer symbols.
- `lvgl_port.c` uses those symbols instead of hardcoded framebuffer addresses.
- `app_freertos.c` cleans D-cache for both framebuffer regions after UI ticks.
- This keeps the LTDC/LVGL memory ownership visible in the linker script and
  avoids hiding framebuffer placement in C magic constants.

## LVGL Configuration

`Application/Core/Inc/lv_conf.h` was customized for the demo:

- RGB565 color depth: `LV_COLOR_DEPTH 16`.
- LVGL memory pool: `LV_MEM_SIZE (192 * 1024U)`.
- OS support enabled through FreeRTOS.
- ST LTDC driver enabled with DMA2D flush support.
- Stock LVGL demos are disabled, including the benchmark demo.
- System monitor support remains enabled, but the demo UI drives the visible
  experience.
- Custom fonts and EEZ-generated assets are used by `Application/ui/`.

## EEZ Studio UI

The stock LVGL demo was replaced by an EEZ Studio UI project:

- Source project: `EmbarcadosUI.eez-project`.
- Generated code: `Application/ui/actions.c`, `screens.c`, `styles.c`,
  `vars.c`, `ui.c`, and related headers.
- Generated assets: `Application/ui/images/`, `Application/ui/fonts/`, and
  `Application/ui/audio/`.
- Runtime UI helpers:
  - `ui_theme.c/h` for dark/light theme handling.
  - `ui_assets.c/h` and `ui_assets_pack.c/h` for image access.
  - `ui_topbar_clock.c/h` for the always-visible clock.
  - `ui_main_buttons.c/h` for rebinding generated buttons to app logic.
  - `settingsmenu.c/h` for translated nested menus and slider panels.
  - `ui_datetime.c`, `ui_brightness.c`, `ui_about.c`, `ui_alarms.c`, and
    `ui_restricted.c` for screen-specific behavior.

The generated files are still present, but the runtime-specific work is kept in
separate files where possible so EEZ regeneration is easier to manage.

## Application State And UI Binding

The demo added an application state layer between the services and the UI.

Important files:

- `Application/ui/app_context.c/h` owns current settings and display state.
- `Application/ui/app_process.c/h` owns process-style state transitions,
  temperature setpoint changes, sensor queue draining, alarms, and RGB state.
- `Application/ui/app_alarm_log.c/h` stores user-visible alarm/history events.
- `Application/ui/app_ui_binding.c/h` pushes app state into EEZ/LVGL widgets.

The main runtime loop in `LvglTask()` follows this order:

1. Poll and update app logic with `AppProcess_Tick()`.
2. Run the EEZ UI tick with `ui_tick()`.
3. Update topbar time.
4. Push app-owned values to widgets with `AppUi_PushToWidgets()`.
5. Tick the power-state UI overlay.
6. Run `lv_timer_handler()`.
7. Clean the framebuffer D-cache.

That ordering keeps generated EEZ variables, live service data, and LVGL object
updates from fighting each other.

## Added Demo Services

The project now has FreeRTOS services around the board features presented in
the demo.

| Service | File | Role |
|---|---|---|
| Audio | `Services/svc_audio.*` | Thread-safe queued PCM playback through SAI1/DMA for the MAX98360 path. |
| LED | `Services/svc_led.*` | Periodic ticker for status LEDs, RGB power LED, and backlight animation. |
| Power state | `Services/svc_power_state.*` | OFF/STARTING/ON/SHUTTING_DOWN state machine, input gating, audio/LED transitions. |
| Temperature | `Services/svc_temperature_monitor.*` | Periodic ADC-backed reading service that publishes readings to a queue. |
| Time | `Services/svc_time_monitor.*` | RTC cache and battery-voltage monitoring support. |

## Added Driver Layers

The project added board-facing driver modules:

- `Drivers/led/bsp_led.*` maps logical LEDs to DK2 pins and PWM channels.
- `Drivers/led/led_driver.*` implements reusable digital/PWM LED behavior,
  including transitions, blinking, pulsing, and RGB crossfade.
- `Drivers/temperature/drv_temperature.*` and helpers implement two-channel
  temperature acquisition, filtering, alarm state, plausibility checks, and
  output state.
- `Drivers/time/drv_time.*` and `bsp_time.*` wrap RTC date/time access, epoch
  conversion, elapsed-time helpers, and VBAT sampling.
- `Drivers/sound/sound_types.h` defines shared audio/buzzer data types used by
  the service/UI layers.

## CubeMX Peripheral Changes

`EMBARCADOS.ioc` and the generated `Core/Src/*.c` files configure additional
peripherals beyond the baseline graphics bring-up:

- FreeRTOS 10.4.6 through CMSIS-RTOS2.
- LTDC at 800x480 RGB565 with ST LTDC callbacks enabled.
- DMA2D and GPU2D enabled for graphics support.
- I2C2 for the touch controller.
- ADC1, ADC2, and ADC4 for internal/demo analog inputs.
- RTC using LSE for clock/date-time.
- SAI1 in mono mode at roughly 16 kHz for audio output.
- LPTIM2 and LPTIM3 for RGB LED PWM channels.
- TIM1 channel 3N for display backlight PWM.
- TIM16 channel 1 for a buzzer-capable PWM output.
- USART6 retained as a serial/debug-capable peripheral.
- GPDMA channels for memory/peripheral transfers such as SAI and UART.

## Asset And Tooling Changes

The current project adds assets and conversion tools that did not exist in the
stock LVGL port:

- `DisplayUI/lvgl_demo_assets/` contains dark/light PNG source assets.
- `DisplayUI/fonts/` contains Source Sans font sources.
- `Application/ui/fonts/` contains converted LVGL font C files.
- `Application/ui/audio/` contains C headers for UI audio cues.
- `tools/raw_to_header.py` and `tools/audio_converter/raw_to_header.py`
  convert raw PCM assets into C headers.
- `.claude/implementations/` documents subsystem design and prompts used during
  implementation.

## What Stayed From The Upstream Port

Several upstream pieces remain intentionally:

- STM32U5G9J-DK2 board target and MCU.
- STM32CubeIDE project model.
- HAL/CubeMX-generated `Core/` structure.
- STM32 HAL, CMSIS, and BSP driver base in `Drivers/`.
- LVGL as a submodule under `Middlewares/lvgl`.
- LTDC 800x480 RGB565 display strategy.
- DK2-oriented debug/launch metadata where it still describes the hardware.

## Practical Reproduction Order

To reproduce this transformation from the upstream port:

1. Clone the upstream DK2 LVGL port with submodules.
2. Create or regenerate a CubeMX project for the same MCU/board, using the DK2
   display and touch baseline.
3. Enable FreeRTOS/CMSIS-RTOS2 and add the extra demo peripherals in CubeMX.
4. Move handwritten LVGL configuration and port code to `Application/Core/`.
5. Add linker symbols for two full-size RGB565 LTDC framebuffers.
6. Replace the stock LVGL demo entry point with `LvglTask()`.
7. Import or generate the EEZ Studio UI into `Application/ui/`.
8. Add app state, process state, UI binding, theme, menu, clock, alarm, and
   screen helper modules.
9. Add driver and service layers for LED/backlight, audio, power state,
   temperature, and time.
10. Add source assets, converted C assets, and conversion tools.
11. Update README/project docs to describe the Embarcados demo.
12. Run source scans and a firmware build after CubeIDE regenerates the makefile.

## Notes And Caveats

- This document is based on the current repository shape plus the upstream
  README and repository tree. It is a migration narrative, not a byte-for-byte
  diff against every upstream commit.
- Generated EEZ files can be overwritten by EEZ Studio. Keep custom behavior in
  separate app files or user-code regions whenever possible.
- Generated CubeMX files can be overwritten by CubeMX. Keep application code
  outside `Core/` or inside preserved user-code regions.
- After deleting stale generated build output, rebuild from STM32CubeIDE so the
  current `.cproject`, `.ioc`, and source list produce a fresh makefile.
