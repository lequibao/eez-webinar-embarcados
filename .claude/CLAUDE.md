# STM32U5G9J-DK2 Embedded Demo Firmware

**MCU**: STM32U5G9ZJTxQ (Cortex-M33, LQFP144). 4 MB Flash, ~3 MB RAM (750K SRAM1 + 2258K SRAM2/3/4).
**Stack**: STM32CubeIDE / GCC, FreeRTOS 10.4.6 (CMSIS-RTOS v2), LVGL via EEZ Studio export, 800x480 RGB565.
**Files**: `STM32U5G9J-DK2.ioc`, `STM32U5G9xx_FLASH.ld`.

This project is a stripped-down demo showcasing the building blocks of a typical
graphical embedded product on the DK2 board: LVGL UI, I2S audio, RGB LED control,
display brightness control, menu navigation, variable display, RTC, and analog
input.

## Layout
- `Core/` — CubeMX-generated peripheral inits, `app_freertos.c`, `FreeRTOSConfig.h`
- `Application/Core/` — `lvgl_port.c`, `syscalls.c`
- `Application/ui/` — EEZ Studio LVGL export + handwritten `usercode/` (actions, languages, vars)
- `Services/` — FreeRTOS service tasks (`svc_audio`, `svc_led`, `svc_temperature_monitor`, `svc_time_monitor`)
- `Drivers/` — HAL/LL, BSP, and small custom drivers (`sound/`, `led/`, `temperature/`, `time/`)
- `Middlewares/` — FreeRTOS kernel, CMSIS-RTOS2 wrapper

## Rules
- All hand-written code goes inside `/* USER CODE BEGIN/END */` — anything else gets clobbered on `.ioc` regen. Note `.ioc` regens in commits.
- HAL by default (LL only if asked). C11. No C++ in `Core/` (OK in `Application/ui/`). Module-prefixed names (`SvcAudio_`, `BspLed_`). `stdint.h` fixed-width types.
- HAL timebase = **TIM6** (SysTick is FreeRTOS). Use `HAL_Delay` or `osDelay`, never SysTick.
- `FromISR()` APIs require NVIC priority ≥ 5. JPEG ISR (prio 7) is above ceiling — **no FreeRTOS calls** from it.
- Watch priority inversion when adding mutexes/semaphores.

## FreeRTOS
Heap_4 80 KB. Tick 1 kHz. 56 priorities. Dynamic+static both on.

| Task | Stack | Prio | Purpose |
|---|---|---|---|
| defaultTask | 512 B | Normal | Idle (10 ms) |
| lvglTask | ~100 KB | AboveNormal | `ui_init`, `lv_timer_handler` loop |
| ledTask | 1 KB | Low | `BspLed_Tick` @ 20 ms (LEDs + backlight pulse) |
| audioTask | 2 KB | Normal | Buzzer + I2S queue |
| tempMonTask | 1 KB | Normal | ADC1 / ADC4 poll + queue |
| timeMonTask | 1 KB | Normal | RTC tick |

## DMA / Cache
- DCACHE1+2 active — flush before DMA TX, invalidate after RX.
- DMA2D + GPU2D owned by LVGL.

## Peripherals (kept for the demo)
| Periph | Use | Pins/Notes |
|---|---|---|
| LTDC | Display | 800x480 RGB565, double-buffered |
| I2C2 | Touch GT911 | 0x70 |
| SAI1 | I2S audio out (MAX98360) | |
| TIM16 CH1 | Buzzer | PB8 |
| LPTIM2/3 | Power LED RGB | PA4 B / PA7 G / PB0 R |
| LPTIM1   | Display backlight PWM | PB1 (open-drain) |
| ADC1/4 | Analog input demo | TEMP_1 / TEMP_2 channels + VREF |
| RTC | Wall clock | |

## GPIO
| Pin | Name | Note |
|---|---|---|
| PE2 / PC13 / PF2 / PB4 / PB5 / PG15 | LED_GREEN/YELLOW/RED/BLUE/ORANGE/WHITE | Status |
| PB1 | LCD_BL_CTRL | open-drain |
| PE15 | LCD_DISP_EN | |

Other peripherals (extra I2C buses, USARTs, FDCAN, OCTOSPI, motor TIMs, etc.)
remain in the `.ioc` for board completeness but are not wired up by the demo
application — feel free to enable them when extending the demo.
