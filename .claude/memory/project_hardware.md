---
name: Hardware Configuration
description: STM32U5G9ZJT6Q hardware specs, clocks, memory, and peripheral map for the STM32U5G9J-DK2 demo
type: project
---

MCU: STM32U5G9ZJT6Q (Cortex-M33, LQFP144, TrustZone disabled)
SYSCLK: 64 MHz (PLL1 from HSE 16 MHz), all APB buses at 64 MHz
HAL timebase: TIM6 (SysTick reserved for FreeRTOS)
Heap: 4 KB, Stack: 4 KB (MCU), FreeRTOS heap: 80 KB (heap_4)
Power supply: SMPS

**Why:** This is the core hardware reference — needed to validate clock configs, DMA setups, and IRQ priorities.
**How to apply:** Use these specs when writing peripheral init code, calculating timer prescalers, or checking DMA/IRQ configurations.
