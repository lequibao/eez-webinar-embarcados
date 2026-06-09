# STM32U5 Demo Firmware Scaffolding and Architecture Documentation Prompt

You are a senior embedded firmware architect and STM32 developer.

Your task is to scaffold a complete, maintainable STM32U5 demo firmware project and generate technical architecture diagrams explaining how the project is structured, how modules depend on each other, and how this demo was built with the assistance of coding agents.

The target project is an STM32U5 embedded demo using LVGL on a 7-inch 800x480 RGB565 touchscreen. The project should be suitable for a technical webinar/demo and must clearly show clean embedded architecture, hardware abstraction, UI integration, and AI-assisted development workflow.

---

## 1. Main Objective

Create a complete STM32U5 firmware scaffold with:

- Clean layered architecture
- STM32CubeIDE-compatible structure
- LVGL-based UI integration
- FreeRTOS-ready task separation
- Hardware abstraction layer
- Board support package
- Application logic layer
- UI binding layer
- Demo peripherals simulated or abstracted
- Documentation and architecture diagrams
- Clear explanation of how coding agents were used to accelerate the project

The project must compile after the scaffold is generated, even if some hardware functions are mocked.

---

## 2. Target Hardware and Demo Context

Assume the target is an STM32U5-based board, preferably STM32U5G9J-DK2 or equivalent.

The demo system includes:

- 7-inch capacitive touchscreen
- 800x480 display
- RGB565 color format
- LVGL 9.x
- RGB status LED
- Display brightness control
- Audio feedback / buzzer abstraction
- Analog input simulation
- Analog output simulation
- Pressure sensor input simulation
- Start/stop process control
- Setpoint increase/decrease controls
- Runtime theme switching: dark / light
- Runtime language switching
- Sidebar navigation with:
  - Home
  - Settings
  - Info

The project is a demo, but the code must be structured as if it could evolve into a real industrial or medical embedded product.

---

## 3. Required Firmware Architecture

Use the following layered structure:

```text
Application Layer
    |
UI Binding Layer
    |
Service Layer
    |
Driver Abstraction Layer
    |
Board Support Package
    |
STM32 HAL / LL / Middleware
    |
Hardware
```

### 3.1 Hardware Layer

Represents physical components:

- STM32U5 MCU
- Display
- Touch controller
- RGB LED
- Buzzer/audio output
- ADC input
- DAC/PWM analog output
- External pressure sensor or simulated pressure input

No application logic must be placed here.

---

### 3.2 STM32 HAL / Middleware Layer

This layer contains STM32Cube-generated code and middleware:

- HAL drivers
- FreeRTOS
- DMA
- LTDC / display interface, if applicable
- Touch controller interface
- ADC
- DAC or PWM
- Timers
- GPIO
- LVGL port files

Do not manually rewrite CubeMX-generated files unless strictly necessary.

All custom logic must be placed outside generated sections or inside `USER CODE` blocks only when unavoidable.

---

### 3.3 Board Support Package Layer

Create a BSP layer responsible for board-level peripheral access.

Suggested files:

```text
Core/App/bsp/bsp_display.c
Core/App/bsp/bsp_display.h
Core/App/bsp/bsp_touch.c
Core/App/bsp/bsp_touch.h
Core/App/bsp/bsp_led.c
Core/App/bsp/bsp_led.h
Core/App/bsp/bsp_audio.c
Core/App/bsp/bsp_audio.h
Core/App/bsp/bsp_analog.c
Core/App/bsp/bsp_analog.h
Core/App/bsp/bsp_pressure.c
Core/App/bsp/bsp_pressure.h
```

The BSP must expose simple board-level APIs such as:

```c
void bsp_display_init(void);
void bsp_display_set_brightness(uint8_t percent);

void bsp_led_set_rgb(uint8_t r, uint8_t g, uint8_t b);

void bsp_audio_beep(uint16_t frequency_hz, uint16_t duration_ms);

uint16_t bsp_analog_read_raw(void);
void bsp_analog_write_percent(uint8_t percent);

float bsp_pressure_read_kpa(void);
```

---

### 3.4 Driver Abstraction Layer

Create hardware-independent drivers where useful.

Suggested files:

```text
Core/App/drivers/led_controller.c
Core/App/drivers/led_controller.h
Core/App/drivers/audio_feedback.c
Core/App/drivers/audio_feedback.h
Core/App/drivers/pressure_sensor.c
Core/App/drivers/pressure_sensor.h
Core/App/drivers/analog_io.c
Core/App/drivers/analog_io.h
```

Rules:

- Drivers must not directly depend on application screens.
- Drivers may depend on BSP interfaces.
- Keep the drivers reusable.
- Avoid global mutable state unless strictly needed.
- Prefer context structs for stateful modules.
- Avoid dynamic allocation unless justified.

Example design style:

```c
typedef struct
{
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    bool enabled;
} led_controller_state_t;
```

---

### 3.5 Service Layer

The service layer coordinates system behavior.

Suggested files:

```text
Core/App/services/process_service.c
Core/App/services/process_service.h
Core/App/services/settings_service.c
Core/App/services/settings_service.h
Core/App/services/alarm_service.c
Core/App/services/alarm_service.h
Core/App/services/language_service.c
Core/App/services/language_service.h
Core/App/services/theme_service.c
Core/App/services/theme_service.h
```

Required services:

#### Process Service

Controls demo process state:

```c
typedef enum
{
    PROCESS_STATE_IDLE = 0,
    PROCESS_STATE_RUNNING,
    PROCESS_STATE_PAUSED,
    PROCESS_STATE_ERROR
} process_state_t;
```

Functions:

```c
void process_service_init(void);
void process_service_start(void);
void process_service_stop(void);
void process_service_set_setpoint(float value);
float process_service_get_setpoint(void);
float process_service_get_pressure(void);
process_state_t process_service_get_state(void);
void process_service_task_10ms(void);
void process_service_task_100ms(void);
```

#### Settings Service

Stores runtime settings:

- Brightness
- Volume
- Language
- Theme
- LED color
- Process setpoint

#### Alarm Service

Handles demo alarms:

- Sensor disconnected
- Pressure too high
- Pressure too low
- Internal error
- Communication timeout simulation

#### Theme Service

Controls dark/light mode.

#### Language Service

Controls text language switching.

---

### 3.6 Application Layer

Create the high-level application coordinator.

Suggested files:

```text
Core/App/app_main.c
Core/App/app_main.h
Core/App/app_tasks.c
Core/App/app_tasks.h
Core/App/app_events.c
Core/App/app_events.h
Core/App/app_config.h
```

Application responsibilities:

- Initialize BSP
- Initialize drivers
- Initialize services
- Initialize UI
- Start FreeRTOS tasks
- Dispatch events
- Keep UI and application logic separated

The application must not directly manipulate LVGL widgets except through the UI binding layer.

---

### 3.7 UI Layer

The UI layer must integrate with LVGL but keep generated UI code isolated.

Suggested files:

```text
Core/App/ui/ui_app.c
Core/App/ui/ui_app.h
Core/App/ui/ui_bindings.c
Core/App/ui/ui_bindings.h
Core/App/ui/ui_theme.c
Core/App/ui/ui_theme.h
Core/App/ui/ui_language.c
Core/App/ui/ui_language.h
Core/App/ui/ui_events.c
Core/App/ui/ui_events.h
Core/App/ui/ui_screens.c
Core/App/ui/ui_screens.h
```

Rules:

- Do not edit EEZ Studio / SquareLine / LVGL-generated files directly unless unavoidable.
- Create wrapper/binding files around generated UI.
- Only one GUI task may call LVGL APIs.
- Other tasks must send events/messages to the GUI task.
- The LVGL task must periodically call `lv_timer_handler()`.
- UI update functions must be explicit and centralized.

Example UI binding functions:

```c
void ui_bindings_set_pressure(float pressure_kpa);
void ui_bindings_set_setpoint(float setpoint_kpa);
void ui_bindings_set_process_state(process_state_t state);
void ui_bindings_set_brightness(uint8_t percent);
void ui_bindings_set_theme(ui_theme_mode_t mode);
void ui_bindings_set_language(ui_language_t language);
void ui_bindings_show_alarm(const char *message);
```

---

## 4. FreeRTOS Task Model

Create a task model that can work with or without FreeRTOS enabled.

When FreeRTOS is enabled, use these tasks:

```text
GuiTask
    - Owns all LVGL calls
    - Runs lv_timer_handler()
    - Processes UI event queue

ProcessTask
    - Runs process simulation
    - Updates pressure values
    - Handles process state machine

InputTask
    - Reads buttons, touch events, ADC, simulated inputs

OutputTask
    - Updates RGB LED, buzzer, analog output, brightness

SystemTask
    - Handles diagnostics, heartbeat, watchdog, system status
```

Use event queues or message queues between tasks.

Do not allow non-GUI tasks to call LVGL directly.

---

## 5. Event Model

Create a central event model.

Suggested file:

```text
Core/App/app_events.h
```

Example:

```c
typedef enum
{
    APP_EVENT_NONE = 0,

    APP_EVENT_PROCESS_START,
    APP_EVENT_PROCESS_STOP,
    APP_EVENT_SETPOINT_INC,
    APP_EVENT_SETPOINT_DEC,

    APP_EVENT_PRESSURE_UPDATED,
    APP_EVENT_ALARM_RAISED,
    APP_EVENT_ALARM_CLEARED,

    APP_EVENT_THEME_CHANGED,
    APP_EVENT_LANGUAGE_CHANGED,
    APP_EVENT_BRIGHTNESS_CHANGED,
    APP_EVENT_VOLUME_CHANGED,

    APP_EVENT_SYSTEM_ERROR
} app_event_id_t;
```

Create an event payload structure:

```c
typedef struct
{
    app_event_id_t id;

    union
    {
        float value_f;
        uint32_t value_u32;
        void *ptr;
    } data;

} app_event_t;
```

---

## 6. UI Screens Required

Scaffold the following screens:

### Home Screen

Must show:

- Current pressure
- Setpoint
- Process state
- Circular status marker
- Progress bar
- Arc indicator
- Start/stop button
- Increase/decrease setpoint buttons
- Current theme/language indicator

### Settings Screen

Must show:

- Brightness control
- Volume control
- RGB LED color control
- Theme switch
- Language switch
- Simulation controls

### Info Screen

Must show:

- Project name
- Firmware version
- Build date/time
- Board name
- LVGL version
- Explanation that the project was scaffolded and documented using coding agents

---

## 7. Required Diagrams

Generate diagrams in Mermaid format inside the documentation.

Create the following files:

```text
docs/architecture.md
docs/dependencies.md
docs/runtime_flow.md
docs/agent_workflow.md
docs/tasks.md
docs/build_structure.md
```

---

### 7.1 Architecture Diagram

Create a Mermaid diagram showing:

```text
Hardware
STM32 HAL / Middleware
BSP
Drivers
Services
Application
UI Bindings
LVGL UI
```

Use this style:

```mermaid
flowchart TD
    HW[Hardware]
    HAL[STM32 HAL / Middleware]
    BSP[Board Support Package]
    DRV[Driver Abstraction Layer]
    SVC[Service Layer]
    APP[Application Layer]
    UIB[UI Binding Layer]
    UI[LVGL UI]

    HW --> HAL
    HAL --> BSP
    BSP --> DRV
    DRV --> SVC
    SVC --> APP
    APP --> UIB
    UIB --> UI
```

---

### 7.2 Dependency Diagram

Show which modules are allowed to depend on which layers.

Rules:

- Application may depend on services and UI bindings.
- Services may depend on drivers.
- Drivers may depend on BSP.
- BSP may depend on STM32 HAL.
- UI bindings may depend on LVGL and application event types.
- LVGL generated UI must not depend directly on services, drivers, or BSP.

---

### 7.3 Runtime Flow Diagram

Show the runtime flow:

```text
Touch event
→ UI event callback
→ UI binding
→ App event queue
→ Service update
→ Driver/BSP output
→ UI refresh message
→ GUI task
→ LVGL redraw
```

---

### 7.4 FreeRTOS Task Diagram

Show:

- GuiTask
- ProcessTask
- InputTask
- OutputTask
- SystemTask
- Queues between them

---

### 7.5 Agent Workflow Diagram

Create a diagram that explains how coding agents were used:

```text
Human defines requirements
→ Coding agent creates scaffold
→ Coding agent generates module APIs
→ Coding agent creates diagrams
→ Human reviews architecture
→ Coding agent implements modules
→ Human tests on hardware
→ Coding agent fixes integration issues
→ Final reviewed embedded demo
```

Make clear that coding agents accelerate repetitive work, but engineering review remains mandatory.

---

### 7.6 Build Structure Diagram

Generate a tree diagram of the project folders.

Example:

```text
STM32U5_Demo_Project/
├── Core/
│   ├── Inc/
│   ├── Src/
│   └── App/
│       ├── app/
│       ├── bsp/
│       ├── drivers/
│       ├── services/
│       └── ui/
├── Middlewares/
├── Drivers/
├── LVGL/
├── docs/
└── README.md
```

---

## 8. Required Documentation

Create:

```text
README.md
docs/architecture.md
docs/dependencies.md
docs/runtime_flow.md
docs/tasks.md
docs/agent_workflow.md
docs/build_structure.md
docs/coding_rules.md
docs/porting_notes.md
```

The README must include:

- Project overview
- Target hardware
- Main features
- Folder structure
- How to build
- How to integrate with STM32CubeIDE
- How to replace mock drivers with real hardware drivers
- How to update generated UI safely
- How coding agents were used
- Limitations and next steps

---

## 9. Coding Rules

Follow these rules:

- Use C, compatible with STM32CubeIDE.
- Use clear lowercase filenames.
- Use explicit headers for each module.
- Use `static` for private functions.
- Avoid unnecessary global variables.
- Prefer context structs for stateful modules.
- Avoid dynamic memory allocation unless justified.
- Avoid direct dependency from UI to hardware.
- Avoid direct dependency from services to LVGL.
- Avoid direct dependency from generated UI code to drivers.
- Keep STM32Cube-generated code isolated.
- Do not edit generated files unnecessarily.
- Keep all custom code in dedicated user-owned folders.
- Provide mocks/stubs where hardware is unavailable.
- Add comments only where they clarify design intent, not obvious syntax.

---

## 10. Build Requirements

The scaffold must be buildable.

Where real STM32 HAL handles are unavailable, provide weak mock functions or clear integration placeholders.

Use compile-time options in `app_config.h`, for example:

```c
#define APP_USE_FREERTOS              1
#define APP_USE_REAL_HARDWARE         0
#define APP_USE_MOCK_PRESSURE_SENSOR  1
#define APP_USE_MOCK_ANALOG_IO        1
#define APP_USE_LVGL                  1
```

The code should compile in mock mode before hardware integration.

---

## 11. Output Required From the Coding Agent

After execution, provide:

1. Complete folder/file scaffold
2. All `.c` and `.h` files needed for the architecture
3. Mock implementations for BSP and hardware modules
4. UI binding layer
5. Service layer
6. Application event model
7. FreeRTOS-compatible task model
8. Mermaid diagrams
9. README.md
10. Documentation files
11. A final report listing:
   - Files created
   - Architecture decisions
   - Remaining hardware integration points
   - Potential risks
   - Recommended next steps

---

## 12. Quality Checks

Before finishing, verify:

- No service directly includes LVGL headers.
- No driver directly includes LVGL headers.
- Generated UI code is not modified unless documented.
- UI calls are isolated to the GUI task or UI layer.
- BSP is the only layer that directly touches HAL hardware APIs.
- Mock mode can compile without real peripherals.
- All diagrams match the generated folder structure.
- README instructions match actual files.
- Function names in documentation match implemented APIs.

---

## 13. Important Engineering Message

This project must demonstrate that coding agents can accelerate:

- Initial firmware scaffolding
- Repetitive module creation
- API generation
- Documentation
- Diagram generation
- Integration planning

But the project must also show that coding agents do not replace engineering review.

The final architecture must make clear that human validation is still required for:

- Hardware safety
- Timing behavior
- Peripheral configuration
- Electrical assumptions
- Memory usage
- UI performance
- Race conditions
- FreeRTOS scheduling
- LVGL thread-safety
- Final product quality

---

## 14. Start Now

Inspect the existing project structure first.

Then create the scaffold without breaking existing STM32CubeIDE files.

If the project is empty, create the complete folder structure.

If the project already contains CubeMX-generated files, preserve them and add custom code under:

```text
Core/App/
docs/
```

At the end, emit a clear report with all created or modified files.
