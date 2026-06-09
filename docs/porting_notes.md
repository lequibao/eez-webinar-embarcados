# Porting & Integration Notes

How the demo meets real hardware, and where to change things when retargeting or
extending it. Unlike the generic scaffold, this firmware drives **real DK2
peripherals** — there is no mock layer to swap out; the "simulation" knobs are in
`app_process` / `app_context`.

## Build & flash
1. Open `EMBARCADOS.ioc` in STM32CubeMX only if you change peripherals; it
   regenerates `Core/Src/*.c` (USER CODE preserved).
2. Open the project in **STM32CubeIDE**, build the default Debug configuration.
3. Flash with the on-board ST-LINK (or STM32CubeProgrammer).
4. Edit the UI in **EEZ Studio** by opening `EmbarcadosUI.eez-project`, then run
   its build to regenerate `Application/ui/screens.c` etc.

## Hardware integration points (real peripherals)

| Subsystem | Peripheral / pins | Driver entry | Notes |
|---|---|---|---|
| Display | LTDC, 800×480 RGB565, double-buffered | `lvgl_port.c` | Framebuffers placed by the linker script; DCACHE-clean each frame |
| Touch | GT911 on I2C2 @ 0x70 | LVGL indev / BSP | Input gated by `svc_power_state` until power-on |
| Audio | MAX98360 on SAI1 (I2S), circular DMA | `svc_audio` → SAI1 | PCM assets in `Application/ui/audio/`; buzzer on TIM16 CH1 (PB8) |
| Status LEDs | PE2/PC13/PF2/PB4/PB5/PG15 | `bsp_led` | Digital, active-high |
| RGB power LED | R=PB0 (LPTIM3), G=PA7 / B=PA4 (LPTIM2) | `bsp_led` / `led_driver` | Common-anode, low-side NMOS, PWM |
| Backlight | LCD_BL_CTRL = PB1 (TIM1_CH3N) | `BspLed_SetBacklight` | Open-drain; 0 % maps to OFF |
| Analog in | ADC1 (TEMP_2/PB2) + ADC4 (TEMP_1/PG0) + VREF | `drv_temperature` / `svc_temperature_monitor` | PT1000 + diff-amp network; conversion in `temperature_acq.c` |
| Clock | RTC | `drv_time` / `svc_time_monitor` | Cached epoch + battery mV |
| Power button | PW_SW EXTI | `SvcPowerState_NotifyButtonFromISR` | Drives the OFF/STARTING/ON/SHUTTING_DOWN FSM |

## Where the "simulation" controls live
The scaffold imagines mock pressure/analog modules behind `app_config.h` flags.
Here the equivalents are explicit functions on the process layer:

- `AppProcess_SimulateSensorError()` / `AppProcess_ClearSensorError()` — inject a
  fake sensor fault to exercise the WARNING/ALARM path without unplugging a probe.
- `AppProcess_SetRgbOverride(r,g,b)` — manual RGB demo; holds until the next
  process-state transition reasserts the state colour.
- `AppProcess_SelectMode(app_op_mode_t)` — MANUAL / AUTOMATIC / HARDWARE_TEST /
  CALIBRATION / DEMONSTRATION / SERVICE.

## Retargeting checklist

To move to another STM32U5 board or change the demo quantity:

1. **Pins & clocks** — update `EMBARCADOS.ioc` in CubeMX, regenerate. Re-check
   NVIC priorities (`FromISR` users must stay ≥ 5; keep JPEG above the ceiling).
2. **BSP wiring** — `bsp_led.h` documents every LED/PWM pin; update the inventory
   enum + HAL channel mapping there only. Application code is pin-agnostic.
3. **Sensor math** — to use a different analog quantity, replace the conversion in
   `Drivers/temperature/temperature_acq.c` and the limits/units in `app_context`
   (`temperature_*_x10` fields). The queue/struct shape can stay.
4. **Framebuffer / cache** — if you change resolution or memory layout, update
   the linker script symbols (`__ltdc_fb1_start__`, `__ltdc_fb2_start__`),
   `LVGL_FB_SIZE_BYTES` in `app_freertos.c`, and the DCACHE clean range.
5. **UI** — edit in EEZ Studio; keep post-`ui_init()` glue in the `ui_*` modules
   so it survives regen.

## Known constraints / risks
- **`lvglTask` stack is ~103 KB** — the dominant RAM consumer. Re-measure
  high-water mark if you add LVGL features.
- **DCACHE coherency** is manual; a missed clean shows as stale/tearing pixels.
- **Single GUI task** is an invariant, not a suggestion — never call LVGL from a
  service.
- **Generated code is regenerated** — `.ioc` and `.eez-project` are the sources
  of truth for `Core/Src/*` and `Application/ui/screens.c`; don't hand-fix the
  outputs.
- The EEZ project file must remain **UTF-8 without BOM** (see
  [coding_rules.md](coding_rules.md)).
