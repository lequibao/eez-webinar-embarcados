---
name: CubeMX Code Placement
description: All hand-written code must go inside USER CODE sections to survive CubeMX regeneration
type: feedback
---

Always place code inside `/* USER CODE BEGIN ... */` / `/* USER CODE END ... */` blocks in CubeMX-generated files.

**Why:** CubeMX regeneration from the .ioc file overwrites everything outside these blocks, destroying custom code.
**How to apply:** When writing or modifying any file that CubeMX generates (main.c, gpio.c, i2c.c, stm32u5xx_it.c, app_freertos.c, etc.), identify the correct USER CODE section and write there. Never place code outside these boundaries.
