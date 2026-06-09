# AI-Assisted Development Workflow

This demo was built and is maintained with coding agents in the loop. The agents
accelerate the repetitive and mechanical work; **engineering review stays
mandatory** for anything touching hardware, timing, or safety.

```mermaid
flowchart TD
    REQ["Human defines requirements<br/>(board, peripherals, UI, demo goals)"]
    SCAF["Agent scaffolds structure<br/>(layers, module skeletons, headers)"]
    API["Agent generates module APIs<br/>(svc_*, drv_*, bsp_*, app_*)"]
    DOC["Agent writes docs + Mermaid diagrams"]
    REV1{"Human reviews architecture"}
    IMPL["Agent implements modules<br/>(drivers, services, UI bindings)"]
    HWTEST{"Human tests on DK2 hardware"}
    FIX["Agent fixes integration issues<br/>(cache, DMA, timing, regen glue)"]
    REV2{"Human validates safety + timing"}
    DONE["Reviewed embedded demo"]

    REQ --> SCAF --> API --> DOC --> REV1
    REV1 -->|approve| IMPL
    REV1 -->|rework| SCAF
    IMPL --> HWTEST
    HWTEST -->|defects| FIX --> HWTEST
    HWTEST -->|pass| REV2
    REV2 -->|approve| DONE
    REV2 -->|concerns| IMPL
```

## Where agents added the most leverage

| Task | Agent contribution | Human responsibility |
|---|---|---|
| Initial scaffolding | Layer folders, header skeletons, naming | Approve the layering |
| API generation | Consistent `Module_Verb` signatures, enums, status codes | Confirm semantics |
| Repetitive modules | LED engine modes, audio asset wiring, vars setters | Spot-check edge cases |
| Documentation | This `docs/` set, kept in sync with the tree | Verify it matches reality |
| Diagram generation | Mermaid architecture/flow/task diagrams | Confirm accuracy |
| Integration debugging | DCACHE flush placement, EEZ-regen glue, queue plumbing | Validate on scope/hardware |

## What agents must NOT be trusted to finalize alone

Per the project's own rules, human validation remains required for:

- **Hardware safety** — heater control, over-temperature handling, power FSM.
- **Timing behaviour** — LVGL frame budget, DMA completion, ISR latency.
- **Peripheral configuration** — `.ioc` pin/clock/NVIC choices.
- **Electrical assumptions** — open-drain backlight, common-anode RGB drive.
- **Memory usage** — ~103 KB `lvglTask` stack, Heap_4 sizing, framebuffer placement.
- **UI performance** — render time, cache coherency for the LTDC framebuffer.
- **Race conditions & FreeRTOS scheduling** — priority inversion, queue depth.
- **LVGL thread-safety** — the single-GUI-task invariant.

## Guardrails baked into the repo

- Generated files (CubeMX `Core/Src/*.c`, EEZ `Application/ui/screens.c` etc.)
  are treated as **read-only**; agent-authored glue lives in `USER CODE` blocks
  or in separate `app_*` / `ui_*` files re-applied after each regen. See
  [coding_rules.md](coding_rules.md).
- Agent memory under `.claude/` records project-specific gotchas (e.g. the EEZ
  project must be saved without a UTF-8 BOM, CubeMX regen clobbers `ui.c`) so the
  same mistakes are not repeated across sessions.
