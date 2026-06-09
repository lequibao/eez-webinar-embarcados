---
name: FreeRTOS Safety Rules
description: Critical FreeRTOS IRQ priority rules and constraints for STM32U5 project
type: project
---

NVIC Priority Group 4 (4-bit preempt, 0 sub-priority).
FreeRTOS-safe IRQ ceiling: priority >= 5. Priorities 0-4 must NEVER call FromISR() APIs.

Critical mapping:
- Priority 0: HardFault, BusFault, UsageFault, MemManage, TIM6 (HAL tick) — NOT safe
- Priority 5: LTDC, DMA2D, GPU2D, GPDMA1, HSPI1, EXTI1/5, OTG_HS — SAFE
- Priority 7: JPEG — NOT safe (above FreeRTOS ceiling, must defer via flag)
- Priority 15: PendSV, SysTick — FreeRTOS internal

**Why:** Calling FreeRTOS APIs from unsafe priority levels causes hard faults or data corruption.
**How to apply:** Always verify IRQ priority before using xSemaphoreGiveFromISR, xQueueSendFromISR, etc. JPEG ISR must set a flag and let a task process the event.
