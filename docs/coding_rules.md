# Coding Rules

These are the conventions actually followed in the tree. They exist mostly to
survive the two code generators (CubeMX and EEZ Studio) and to keep the layering
in [dependencies.md](dependencies.md) intact.

## Language & style
- **C11**, GCC / STM32CubeIDE. No C++ in `Core/` (C++ is tolerated only in the
  EEZ-generated `Application/ui/`).
- Fixed-width types from `<stdint.h>`; `<stdbool.h>` for flags.
- **Module-prefixed names**, `Module_Verb()` style: `SvcAudio_`, `BspLed_`,
  `AppProcess_`, `AppContext_`, `UiTheme_`, `Temperature_`, `Languages_`.
- Filenames are lowercase with the module prefix (`svc_audio.c`, `bsp_led.h`).
- `static` for everything not in the public header. Prefer **context structs**
  over loose globals for stateful modules (`app_context_t`, `LedState`,
  `TempChannelState`).
- Avoid dynamic allocation; the demo runs on Heap_4 with fixed task stacks.
- Comment **design intent**, not syntax. The headers carry the contract; keep
  them current.

## Generator survival (the most important rules)
- **All hand-written code in CubeMX files goes inside `/* USER CODE BEGIN/END */`.**
  Anything outside is clobbered on `.ioc` regen. The `.ioc` is committed.
- **Never hand-edit EEZ-generated UI** (`screens.c`, `vars.c`, `actions.c`,
  `styles.c`, `images/`, `fonts/`). Put behaviour in `app_*` / `ui_*` modules and
  re-apply it from `lvglTask` after `ui_init()` (see `app_freertos.c:LvglTask`).
- **Save `EmbarcadosUI.eez-project` as UTF-8 *without* a BOM.** A BOM makes EEZ
  Studio fail to open the project (`JSON.parse` chokes on the leading `﻿`).
  Do not rewrite it with PowerShell `Out-File`/`Set-Content`, which add a BOM.

## Layering discipline
- No `#include "lvgl…"` in `Services/` or `Drivers/`.
- No `#include "app_context.h"` / `app_process.h` in `Services/` — cross-task
  state moves through a CMSIS-RTOS queue.
- Generated UI (`actions.c`) calls only application entry points
  (`AppProcess_*`, `AppContext_*`), never `Svc*` / `Bsp*` directly.
- The BSP (`bsp_led`, `bsp_time`) is the only custom layer that touches HAL
  handles.

## RTOS & hardware
- HAL timebase is **TIM6**; SysTick belongs to FreeRTOS. Use `osDelay` /
  `HAL_Delay`, never SysTick.
- `…FromISR()` APIs require **NVIC priority ≥ 5**. The JPEG ISR (prio 7) is above
  the FreeRTOS ceiling — it makes **no** FreeRTOS calls.
- Only `lvglTask` calls LVGL.
- **DCACHE1/2 are active**: clean before a DMA TX (e.g. LTDC framebuffer),
  invalidate after a DMA RX. The frame loop cleans the framebuffers every frame.
- Watch priority inversion when introducing mutexes/semaphores.

## Quality checks before merging
- [ ] Builds clean in STM32CubeIDE (default Debug config).
- [ ] No service/driver pulls in LVGL or application headers.
- [ ] UI calls confined to `lvglTask` / the UI layer.
- [ ] Generated files unmodified (diff only shows `USER CODE` / `app_*` / `ui_*`).
- [ ] Function names in these docs still match the headers.
- [ ] `.ioc` and `.eez-project` changes are intentional and reviewed in the diff.
