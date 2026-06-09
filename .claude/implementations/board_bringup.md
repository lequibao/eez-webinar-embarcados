# Prompt To build the project starting from the LVGL DK2 Port

Use the following prompt with a coding agent to reproduce the same kind of
result from the upstream LVGL STM32U5G9J-DK2 port.

```text
You are working inside a cloned STM32CubeIDE project based on:

https://github.com/lvgl/lv_port_stm32u5g9j-dk2

Goal:
Convert the stock LVGL STM32U5G9J-DK2 port into an Embarcados presentation demo
firmware for the STM32U5G9J-DK2 discovery kit.

Keep:
- STM32U5G9J-DK2 board target.
- STM32U5G9ZJTxQ MCU.
- 800x480 RGB565 LTDC display.
- Capacitive touch.
- LVGL under Middlewares/lvgl.
- STM32CubeIDE/CubeMX project style.
- HAL/CMSIS/BSP foundation.

Change the project into a full embedded demo with this structure:
- Core/: CubeMX-generated HAL startup, peripheral init, interrupt glue, and RTOS bootstrap.
- Application/Core/: handwritten LVGL port and lv_conf.h.
- Application/ui/: EEZ Studio LVGL export plus app-owned UI helpers.
- Services/: FreeRTOS services for audio, LED/backlight, power state, temperature, and time.
- Drivers/led/: LED state engine and DK2 board LED/backlight mapping.
- Drivers/sound/: shared sound data types.
- Drivers/temperature/: two-channel temperature acquisition and demo alarm logic.
- Drivers/time/: RTC/date-time and VBAT helper.
- DisplayUI/: source UI/audio/font assets.
- tools/: audio/image helper scripts.
- .claude/implementations/: implementation notes.

Project setup:
1. Rename or add the CubeMX project file as EMBARCADOS.ioc.
2. Keep hardware-facing DK2 names where they describe the board, but make README
   and UI metadata describe an Embarcados embedded demo.
3. Update the local README with board, display, audio, LED, RTC, analog input,
   build, and repository layout information.

RTOS requirements:
1. Enable FreeRTOS 10.4.6 with CMSIS-RTOS2.
2. In Core/Src/main.c, initialize all CubeMX peripherals, initialize the kernel,
   call MX_FREERTOS_Init(), and start the scheduler.
3. In Core/Src/app_freertos.c, create:
   - defaultTask with a small idle loop.
   - lvglTask with enough stack for LVGL/EEZ rendering.
4. Start these service layers from MX_FREERTOS_Init():
   - SvcLed_Start()
   - SvcAudio_Start()
   - SvcPowerState_Start()
   - SvcTemperatureMonitor_Start()
   - SvcTimeMonitor_Start()
5. Add malloc-failure and stack-overflow hooks that break into the debugger.
6. Add an osThreadDetach() no-op shim if LVGL's CMSIS-RTOS2 integration requires it.

LVGL requirements:
1. Put lv_conf.h under Application/Core/Inc.
2. Set LV_COLOR_DEPTH to 16.
3. Enable LV_USE_OS as LV_OS_FREERTOS.
4. Enable the ST LTDC driver and DMA2D flush support.
5. Disable stock LVGL demos, including benchmark/widgets/music/stress demos.
6. Use a 192 KB LVGL heap unless measurements require a different value.
7. Put lvgl_port.c under Application/Core/Src.
8. Implement lvgl_port_init():
   - lv_init()
   - lv_tick_set_cb(HAL_GetTick)
   - clear two 800x480 RGB565 framebuffers
   - set the first framebuffer as the LTDC address
   - call lv_st_ltdc_create_direct(fb1, fb2, 0)
   - create a pointer input device and set touch_read as the read callback
9. Use linker symbols for the framebuffers:
   - __ltdc_fb1_start__
   - __ltdc_fb2_start__
10. In the LVGL task, clean D-cache for both framebuffer regions after rendering.
11. Gate touch input through a power-state service so touch can be disabled while
    OFF/STARTING/SHUTTING_DOWN overlays are active.
12. Handle the touch IRQ and the power button in the EXTI callback.

Linker requirements:
1. Use STM32U5G9xx_FLASH.ld for the current project.
2. Define two full-size 800x480 RGB565 framebuffer regions.
3. Export __ltdc_fb1_start__, __ltdc_fb1_end__, __ltdc_fb2_start__,
   and __ltdc_fb2_end__.
4. Keep normal data/heap/stack in RAM without overlapping the framebuffers.

CubeMX peripheral requirements:
Configure or preserve:
- LTDC 800x480 RGB565.
- DMA2D.
- GPU2D.
- I2C2 for touch.
- ADC1, ADC2, ADC4 for demo analog/internal channels.
- RTC with LSE.
- SAI1 mono output around 16 kHz for MAX98360-style audio.
- LPTIM2 and LPTIM3 PWM channels for RGB LED.
- TIM1 CH3N for display backlight PWM.
- TIM16 CH1 for buzzer-capable PWM.
- USART6 for serial/debug use.
- GPDMA channels for SAI/UART transfers.
- USE_HAL_LTDC_REGISTER_CALLBACKS enabled.

EEZ/LVGL UI requirements:
1. Add an EEZ Studio project named EmbarcadosUI.eez-project.
2. Export generated UI code to Application/ui/.
3. Include generated files:
   - actions.c/h
   - screens.c/h
   - styles.c/h
   - vars.c/h
   - ui.c/h
   - images.c/h
   - fonts.h
   - languages.c/h
4. Create screens for:
   - main
   - settings
   - info/about
   - alarms/history
   - restricted/locked overlay
   - parameter/menu panels
5. Add an always-visible sidebar with home/settings/info navigation.
6. Add dynamic text and translatable strings. Do not bake labels into image assets.
7. Support English, Portuguese, Spanish, Russian, and German where strings exist.
8. Add dark/light theme support with a custom ui_theme.c/h layer.
9. Keep generated files regeneration-safe by putting runtime custom logic in
   separate files where possible.

UI helper modules to create:
- app_context.c/h: central state and settings.
- app_process.c/h: demo process state machine, setpoint changes, sensor handling,
  alarms, and RGB status behavior.
- app_ui_binding.c/h: one-way push from app state into LVGL/EEZ widgets.
- app_alarm_log.c/h: alarm/event ring buffer.
- ui_theme.c/h: dark/light theme application.
- ui_assets.c/h and ui_assets_pack.c/h: image asset access.
- ui_topbar_clock.c/h: topbar time display.
- ui_main_buttons.c/h: rebind generated main buttons after ui_init().
- settingsmenu.c/h: translated menu tree and slider panels.
- ui_datetime.c: date/time setting panel.
- ui_brightness.c: backlight and audio-volume sliders.
- ui_about.c: about/info content.
- ui_alarms.c: alarm list rendering.
- ui_restricted.c: restricted overlay behavior.
- ui_audio_player.h: UI audio feedback helpers with simulator-safe stubs.

LVGL task runtime order:
1. Set default language.
2. Call lvgl_port_init().
3. Call ui_init().
4. Initialize custom UI helpers:
   - UiTopbarClock_Init()
   - UiTheme_Init()
   - UiMainButtons_Init()
   - SettingsMenu_Init()
   - AppContext_Init()
   - AppAlarm_Init()
   - AppProcess_Init()
5. Prime the power-state UI.
6. In the loop:
   - AppProcess_Tick()
   - ui_tick()
   - UiTopbarClock_Tick()
   - AppUi_PushToWidgets()
   - SvcPowerState_UiTick()
   - lv_timer_handler()
   - clean framebuffer D-cache
   - SvcPowerState_OnFramePresented()
   - osDelay() using LVGL's returned sleep time, with a minimum of 1 ms.

Audio requirements:
1. Add a queued SvcAudio service.
2. Provide SvcAudio_PlayFlash(samples, sample_count, volume_pct, repeat, priority).
3. Use SAI1 with DMA for PCM output.
4. Add volume getters/setters.
5. Add Application/ui/audio assets as C headers.
6. Add raw-to-header conversion scripts in tools/.

LED/backlight requirements:
1. Implement a reusable LED state engine for digital and PWM outputs.
2. Add a DK2 board mapping in bsp_led.c/h:
   - status LEDs
   - RGB power LED
   - display backlight
3. Support on/off, brightness, transitions, blink, pulse, and RGB crossfade.
4. Add SvcLed as the periodic ticker task.

Power-state requirements:
1. Implement states OFF, STARTING, ON, SHUTTING_DOWN.
2. Gate touch input when not ON.
3. Drive startup/shutdown feedback through LED/audio/UI overlay behavior.
4. Notify the service from the power-button EXTI ISR.

Temperature/time requirements:
1. Add a two-channel temperature driver with filtering, validity checks, alarms,
   and output state.
2. Add SvcTemperatureMonitor to poll and publish readings to a queue.
3. Add an RTC driver with date/time, epoch conversion, elapsed-time helpers, and
   VBAT measurement.
4. Add SvcTimeMonitor to cache time/battery values for the UI.

Assets and tools:
1. Add dark and light UI source assets under DisplayUI/lvgl_demo_assets/.
2. Add Source Sans font source files under DisplayUI/fonts/.
3. Convert needed fonts into Application/ui/fonts/.
4. Convert needed image assets into Application/ui/images/.
5. Convert needed audio cues into Application/ui/audio/.
6. Keep source assets text-free so LVGL can render labels dynamically.

Documentation:
1. Update readme.md with project purpose, hardware, toolchain, build steps, and
   repository layout.
2. Add implementation notes under .claude/implementations for UI, audio, LED,
   RTC/time, and other demo subsystems.
3. Add an audit or migration note explaining how the upstream LVGL port became
   this demo project.

Quality constraints:
1. Work only inside the opened project folder.
2. Do not modify vendor LVGL/HAL/BSP code unless absolutely required.
3. Prefer CubeMX user-code regions or separate application files for custom code.
4. Keep EEZ-generated code regeneration-safe where possible.
5. Do not include unrelated product/domain residue.
6. Keep names generic and presentation-focused.
7. Avoid stale generated build output in the repository.
8. After implementation, run targeted source scans for stale names and run a
   firmware build from a regenerated CubeIDE makefile.

Acceptance criteria:
- Firmware boots into the custom EEZ/LVGL demo UI, not the stock LVGL demo.
- LVGL uses double-buffered direct LTDC rendering.
- FreeRTOS starts the LVGL task and all service tasks.
- Touch, power button, LED/backlight, audio, RTC/time, and analog demo data are wired.
- UI text is dynamic and translatable.
- Theme, menu, clock, alarm, and main-button helpers run after ui_init().
- Project docs explain the transformation from the upstream DK2 port.
- Source scans do not find unrelated product/domain residue.
- Build succeeds after CubeIDE regenerates the debug/release makefiles.
```
