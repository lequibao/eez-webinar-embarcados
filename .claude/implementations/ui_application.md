# UI Application From-Scratch Implementation Recipe

## Objective

Implement the complete `Application/ui` layer from scratch for the Embarcados
STM32U5G9J-DK2 demo. The result must build in two environments:

- Firmware build: runs on the STM32 target and links real services, BSP code,
  FreeRTOS, RTC, audio, LED/backlight, and temperature monitoring.
- EEZ/LVGL simulator build: compiles the same UI sources on desktop with
  `-DEEZ_LVGL_SIMULATOR`, without pulling in HAL, FreeRTOS, BSP, or target-only
  drivers.

The most important architectural rule is:

> UI code may call hardware-like APIs only through guarded boundary headers.
> In simulator builds those APIs must resolve to small `static inline` stubs.

*This is very important to the EEZ-Studio simulation, because this is the logic that will substitute EEZ-Flow*

This document is intended to be given to a coding agent as an implementation
recipe. It specifies the files, functions, generated EEZ Studio surfaces, and
simulation guards needed to implement `Application/ui` from scratch with the
same structure and behavior.

## Final Folder Shape

The target folder must contain these groups:

```text
Application/ui/
  actions.c / actions.h
  app_alarm_log.c / app_alarm_log.h
  app_audio_feedback.h
  app_context.c / app_context.h
  app_process.c / app_process.h
  app_ui_binding.c / app_ui_binding.h
  fonts.h
  images.c / images.h
  languages.c / languages.h
  screens.c / screens.h
  settingsmenu.c / settingsmenu.h
  structs.h
  styles.c / styles.h
  ui.c / ui.h
  ui_about.c
  ui_alarms.c
  ui_assets.c / ui_assets.h
  ui_assets_pack.c / ui_assets_pack.h
  ui_audio_player.h
  ui_brightness.c
  ui_datetime.c
  ui_hw_compat.h
  ui_main_buttons.c / ui_main_buttons.h
  ui_parameters_splash.c / ui_parameters_splash.h
  ui_restricted.c
  ui_theme.c / ui_theme.h
  ui_topbar_clock.c / ui_topbar_clock.h
  vars.c / vars.h
  audio/*.h and audio/ui_audio.c/h
  fonts/*.c
  images/*.c
```

## Generated Vs Handwritten Ownership

Treat these files as EEZ Studio generated or generated-derived:

- `actions.h`
- `fonts.h`
- `images.c`
- `images.h`
- `screens.c`
- `screens.h`
- `styles.c`
- `styles.h`
- `structs.h`
- `ui.c`
- `ui.h`
- `vars.h`
- image descriptor files in `images/`
- font descriptor files in `fonts/`

Treat these files as application-owned and safe to implement manually:

- `actions.c`
- `app_alarm_log.c/h`
- `app_audio_feedback.h`
- `app_context.c/h`
- `app_process.c/h`
- `app_ui_binding.c/h`
- `languages.c/h`
- `settingsmenu.c/h`
- `ui_about.c`
- `ui_alarms.c`
- `ui_assets.c/h`
- `ui_assets_pack.c/h`
- `ui_audio_player.h`
- `ui_brightness.c`
- `ui_datetime.c`
- `ui_hw_compat.h`
- `ui_main_buttons.c/h`
- `ui_parameters_splash.c/h`
- `ui_restricted.c`
- `ui_theme.c/h`
- `ui_topbar_clock.c/h`
- `vars.c`
- audio descriptor files in `audio/`

Generator boundary note: this repository currently contains generated-derived
behavior in `actions.c`, `ui.c`, and `vars.c`. For a from-scratch
implementation, any behavior that belongs to generated EEZ output must be
authored in EEZ Studio project settings, actions, variables, widgets, assets,
or generation templates and then generated/exported. Keep only the explicitly
app-owned callback bodies/backing storage outside the generator.

## EEZ Studio Authoring Boundary

All changes to generated EEZ Studio surfaces must be made in EEZ Studio first,
then generated/exported into `Application/ui`.

Do not treat `screens.c`, `screens.h`, `ui.c`, `ui.h`, `actions.h`, `vars.h`,
`images.c`, `images.h`, `styles.c`, `styles.h`, `fonts.h`, `structs.h`, image
descriptor files, or font descriptor files as hand-authored source. Their
content is a build artifact of the EEZ Studio project.

If those files need different screens, object names, variable names, actions,
user widgets, image assets, font assets, event bindings, user data, or generated
runtime templates, change the EEZ Studio project (`EmbarcadosUI.eez-project`)
and generate/export.

Only these categories may be manually maintained outside EEZ Studio:

- Application-owned C modules such as `app_context.c`, `app_process.c`,
  `settingsmenu.c`, `ui_theme.c`, and `ui_hw_compat.h`.
- Strong implementations of callbacks declared by generated headers, such as
  the contents of `actions.c`, when the project intentionally keeps callback
  bodies outside the EEZ generator.
- Small compatibility/backing implementations that EEZ declares but does not
  emit, such as app-specific `vars.c` backing storage, provided the EEZ Studio
  variable declarations remain the source of truth.

When an agent sees a mismatch between this document and generated files, the
correct fix is:

1. Open `EmbarcadosUI.eez-project` in EEZ Studio.
2. Apply the missing UI/action/variable/template/asset change there.
3. Generate/export the UI code into `Application/ui`.
4. Run the firmware/simulator build checks, then update handwritten glue if the
   generated interface changed.

## Pinpoint EEZ Studio Generated Changes

The following items must be configured in EEZ Studio, not patched directly in
exported C after generation.

| Generated surface | Change to make in EEZ Studio |
|---|---|
| Screens | Create/export `MAINSCREEN`, `COMMONSCREEN`, `SETTINGSCREEN`, `WIDGETSCREEN`, and `OVERLAYSCREEN` with stable screen IDs. |
| Main screen objects | Name objects exactly as consumed by code: `txt_setpoint`, `txt_temperature`, `temperature_actual`, `temperature_set`, `set_temperature_minus`, `set_temperature_plus`, `btn_start_stop`, `txt_messagebox`, and `ledstatus`. |
| Sidebar user widget | Create `leftsidebar` with `leftsidebar__btn_home`, `leftsidebar__btn_parameter`, `leftsidebar__btn_settings`, and `leftsidebar__modeselect`. |
| Settings screen objects | Create eight settings buttons and labels named `btsettings1..8` and `lbsettings1..8`, plus `lbsettingstitle` and `bt_setclose`. |
| Slider user widget | Create `wgslider` with `wgslider__sliderobj`, `wgslider__setsliderminus`, and `wgslider__setsliderplus`. |
| Numpad user widget | Create `numpad` with digit keys `numpad__key0..9`, `numpad__keydel`, `numpad__keyok`, labels `numpad__obj0..11`, and `numpad__keypadinput`. |
| Date/time user widget | Create `datetime` with calendar `datetime__wgcalendar` and hour roller `datetime__obj12`. Keep minute and second rollers as children 2 and 3 of `objects.datetime`, or update the handwritten lookup code if the child order changes. |
| User-widget exports | Ensure EEZ exports `create_user_widget_leftsidebar`, `create_user_widget_numpad`, `create_user_widget_wgslider`, `create_user_widget_datetime`, and their matching tick functions. |
| Generated actions | Declare actions `action_btn_start_stop`, `action_keypadpress`, `action_btn_side`, `action_btn_main`, `action_btn_settings`, `action_btn_slider`, `action_slbrightnessupdate`, and `action_slupdate`. |
| Sidebar event user data | Bind `action_btn_side` with user data `0` for home, `1` for parameters, and `2` for settings. |
| Main button user data | Bind `action_btn_main` with user data `3` for temperature minus and `4` for temperature plus. |
| Settings button user data | Bind `action_btn_settings` with user data `1..8` for the eight menu buttons and `10` for back/close. |
| Slider events | Bind slider plus/minus buttons to `action_btn_slider`; bind brightness slider value changes to `action_slbrightnessupdate`; bind generic slider value changes to `action_slupdate`. |
| Numpad events | Bind numpad keys to `action_keypadpress` for click feedback. `ui_restricted.c` adds the password callback at runtime. |
| Native variables | Declare/export `display_volume`, `display_temperature_setpoint`, `display_temperature`, `display_status_running`, `settings_menulevel`, `sethour`, `setminute`, `setsecond`, and `display_data`. |
| Date/time flow variables | Ensure `sethour`, `setminute`, and `setsecond` exist as EEZ variables used by the datetime widget. If EEZ does not emit their storage, keep the app-owned backing in `vars.c` synchronized with the EEZ declarations. |
| Images | Import/convert the button, sidebar, slider, splash, background, start/stop, and status assets in EEZ Studio so `images.h` exports the `img_*` symbols referenced by `ui_theme.c`. |
| Fonts | Import/convert Source Sans fonts in EEZ Studio so `fonts.h` exports `ui_font_source_sans_25`, `ui_font_source_sans_l_100`, `ui_font_source_sans_l_45`, `ui_font_source_sans_l_50`, `ui_font_source_sans_sb_20`, `ui_font_source_sans_sb_30`, and `ui_font_source_sans_sb_45`. |
| Generated runtime template | Configure the EEZ Studio generated `ui.c` template so it emits the screen loader helpers, overlay host, no-flow `create_screens()` path, `tick_screen()` path, and sidebar reparenting behavior described below. |

The generated `screens.h` object names are a hard contract with the handwritten
modules. If an object is renamed in EEZ Studio, every use in `ui_theme.c`,
`ui_brightness.c`, `ui_datetime.c`, `ui_restricted.c`, `ui_main_buttons.c`,
`settingsmenu.c`, and `app_ui_binding.c` must be updated in the same change.

## Build Flavor Macro

Use exactly one simulator macro:

```c
EEZ_LVGL_SIMULATOR
```

When it is defined:

- Do not include HAL, BSP, FreeRTOS, service headers, or target-only drivers.
- Do not call `SvcAudio_*`, `BspLed_*`, `BspRgb_*`, `SvcPowerState_*`,
  `SvcTemperatureMonitor_*`, `Time_*`, or CMSIS-RTOS APIs unless they are
  provided through simulator stubs.
- Generate deterministic simulated data for the UI.
- Keep the UI visually interactive in EEZ Studio Docker simulator.

When it is not defined:

- Include and call real firmware services and BSP APIs.
- Use service queues and real RTC/audio/backlight/RGB data.

## Simulation Guard Architecture

### Central Compatibility Header

Create `ui_hw_compat.h` as the single compatibility shim for UI code.

This header must:

- Include `<stdint.h>`.
- Include `screens.h` for `enum ScreensEnum`.
- Include `ui.h` for `loadScreenImmediate()` and `showOverlayHostScreen()`.
- Declare `void loadScreen(enum ScreensEnum screenId);` because `ui.c` defines
  it but the generated `ui.h` surface does not expose it.
- In simulator builds, define no-op or small desktop stubs.
- In firmware builds, include real headers.

Simulator section:

```c
#ifdef EEZ_LVGL_SIMULATOR

typedef enum {
    SOUND_OK = 0,
    SOUND_BUSY,
    SOUND_ERROR
} SoundStatus;

static inline SoundStatus SvcAudio_PlayFlash(const int16_t *samples,
                                             uint32_t sample_count,
                                             uint8_t volume_pct,
                                             int8_t repeat,
                                             uint8_t priority);

static inline void    SvcAudio_SetSongVolumePct(uint8_t volume_pct);
static inline uint8_t SvcAudio_GetSongVolumePct(void);

static inline int BspLed_SetBacklight(uint8_t percent, uint32_t fade_ms);

static inline void UiAudio_PlayClick(void);
static inline void UiAudio_PlaySelect(void);
static inline void UiAudio_PlayBack(void);
static inline void UiAudio_PlayAdjustment(int increase);

typedef enum {
    TIME_OK = 0,
    TIME_ERR_NOT_INIT,
    TIME_ERR_HAL,
    TIME_ERR_LSE,
    TIME_ERR_INVALID_ARG,
    TIME_ERR_ADC,
} Time_Status_t;

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
} Time_DateTime_t;

static inline Time_Status_t Time_GetDateTime(Time_DateTime_t *dt);
static inline Time_Status_t Time_SetDateTime(const Time_DateTime_t *dt);

#else

#include "bsp_led.h"
#include "svc_audio.h"
#include "ui_audio_player.h"
#include "drv_time.h"

#endif
```

Simulator stub behavior:

- `SvcAudio_PlayFlash()` returns `SOUND_OK` and consumes all args with `(void)`.
- `SvcAudio_SetSongVolumePct()` is a no-op.
- `SvcAudio_GetSongVolumePct()` returns `80`.
- `BspLed_SetBacklight()` returns `0`.
- `UiAudio_Play*()` functions are no-ops.
- `Time_GetDateTime()` and `Time_SetDateTime()` read/write a static
  `Time_DateTime_t`, initialized to `2026-05-27 12:00:00`.

Firmware behavior:

- Include `bsp_led.h`, `svc_audio.h`, `ui_audio_player.h`, and `drv_time.h`.
- Let the real symbols resolve from the firmware layers.

### Rules For Other Files

Any UI source that needs audio, backlight, screen switching, or date/time must
include:

```c
#include "ui_hw_compat.h"
```

Only files that need firmware-only service APIs directly may use local guards:

```c
#ifndef EEZ_LVGL_SIMULATOR
#include "cmsis_os2.h"
#include "bsp_led.h"
#include "svc_power_state.h"
#include "svc_temperature_monitor.h"
#else
#include "lvgl/lvgl.h"
#endif
```

Do not sprinkle target headers through random UI files. Extend
`ui_hw_compat.h` first when a UI module needs a new hardware-like API.

## Runtime Initialization

The firmware `lvglTask()` should initialize `Application/ui` in this order:

```c
Languages_SetLanguage(UI_LANGUAGE_ENGLISH);
lvgl_port_init();
ui_init();
UiTopbarClock_Init();
UiTheme_Init();
UiMainButtons_Init();
SettingsMenu_Init();
AppContext_Init();
AppAlarm_Init();
AppProcess_Init();
SvcPowerState_UiTick();
```

The frame loop should run in this order:

```c
AppProcess_Tick();
ui_tick();
UiTopbarClock_Tick();
AppUi_PushToWidgets();
SvcPowerState_UiTick();
sleep_ms = lv_timer_handler();
clean_framebuffer_dcache();
SvcPowerState_OnFramePresented();
osDelay(max(sleep_ms, 1));
```

The ordering matters:

- `AppProcess_Tick()` updates app state before rendering.
- `ui_tick()` lets generated EEZ code run.
- `AppUi_PushToWidgets()` runs after generated code so live values are not
  overwritten by stale EEZ variable state.
- `SvcPowerState_UiTick()` runs after UI updates so overlays can win.

## Generated UI Runtime

### `ui.c`

Configure the EEZ Studio generated `ui.c` template so the exported file:

- Includes `screens.h`, `ui.h`, `images.h`, `actions.h`, and `vars.h`.
- Tracks the active screen as `static int16_t s_currentScreen = -1`.
- Provides:
  - `void loadScreen(enum ScreensEnum screenId)`
  - `void loadScreenImmediate(enum ScreensEnum screenId)`
  - `void showOverlayHostScreen(void)`
  - `void ui_init(void)`
  - `void ui_tick(void)`

`loadScreen()` should animate with `LV_SCR_LOAD_ANIM_FADE_IN`.
`loadScreenImmediate()` should call `lv_scr_load()` directly.

Before loading a screen, reparent `objects.leftsidebar` to `lv_layer_top()` so
it remains visible across screen loads.

`ui_init()` should call:

```c
create_screens();
showOverlayHostScreen();
loadScreen(SCREEN_ID_MAINSCREEN);
```

`ui_tick()` should call:

```c
tick_screen(s_currentScreen);
```

### `screens.h`

Configure the EEZ Studio screens and user widgets so the generated `objects_t`
exposes at least these objects:

- Screens: `mainscreen`, `commonscreen`, `settingscreen`, `widgetscreen`,
  `overlayscreen`.
- Main widgets: `txt_setpoint`, `txt_temperature`, `temperature_actual`,
  `temperature_set`, `set_temperature_minus`, `set_temperature_plus`,
  `btn_start_stop`, `txt_messagebox`, `ledstatus`.
- Sidebar: `leftsidebar`, `leftsidebar__btn_home`,
  `leftsidebar__btn_parameter`, `leftsidebar__btn_settings`,
  `leftsidebar__modeselect`.
- Settings buttons and labels: `btsettings1..8`, `lbsettings1..8`,
  `lbsettingstitle`, `bt_setclose`.
- Slider widget: `wgslider`, `wgslider__sliderobj`,
  `wgslider__setsliderminus`, `wgslider__setsliderplus`.
- Numpad widget: `numpad`, `numpad__key0..9`, `numpad__keydel`,
  `numpad__keyok`, `numpad__keypadinput`, `numpad__obj10`.
- Datetime widget: `datetime`, `datetime__wgcalendar`, `datetime__obj12`.

The generated file must also expose:

```c
void create_user_widget_leftsidebar(lv_obj_t *parent_obj, int startWidgetIndex);
void tick_user_widget_leftsidebar(int startWidgetIndex);
void create_user_widget_numpad(lv_obj_t *parent_obj, int startWidgetIndex);
void tick_user_widget_numpad(int startWidgetIndex);
void create_user_widget_wgslider(lv_obj_t *parent_obj, int startWidgetIndex);
void tick_user_widget_wgslider(int startWidgetIndex);
void create_user_widget_datetime(lv_obj_t *parent_obj, int startWidgetIndex);
void tick_user_widget_datetime(int startWidgetIndex);
```

### `vars.c/h`

Configure the EEZ Studio variables so generated `vars.h` exposes these native
variables:

- `display_volume`
- `display_temperature_setpoint`
- `display_temperature`
- `display_status_running`
- `settings_menulevel`
- `sethour`, `setminute`, `setsecond`
- `display_data`

The app-owned `vars.c` backing implementation must:

- Use fixed static char buffers.
- Avoid `strncpy()`; use a small bounded copy helper.
- Provide `var_int_to_str()` and `var_str_to_int()` helpers for implicit
  fixed-point conversion.
- Provide compatibility aliases for settings labels:
  `get_var_lb_settings_panelN()` and `set_var_lb_settings_panelN()`.
- Provide storage for date/time widget values even if EEZ does not auto-emit
  them into `vars.c`.

## Actions Layer

### `actions.c`

This file implements every callback declared by generated `actions.h`.

Includes:

```c
#include "actions.h"
#include "app_process.h"
#include "settingsmenu.h"
#include "ui.h"
#include "vars.h"
```

Guard hardware/audio includes like this:

```c
#ifndef EEZ_LVGL_SIMULATOR
#include "bsp_led.h"
#include "ui_audio_player.h"
#else
#include "ui_hw_compat.h"
#endif
```

Required callbacks:

- `action_btn_start_stop()`: toggles `AppProcess_Start()` /
  `AppProcess_Stop()` based on `AppContext_GetProcessState()`.
- `action_keypadpress()`: plays `UiAudio_PlayClick()`.
- `action_btn_side()`: handles sidebar user data:
  - `0`: leave menu, select sidebar home, load main screen.
  - `1`: leave menu, select parameter sidebar, open parameters root, load
    settings screen.
  - `2`: leave menu, select settings sidebar, open settings root, load
    settings screen.
- `action_btn_main()`: handles temperature minus/plus user data:
  - `3`: decrement temperature setpoint.
  - `4`: increment temperature setpoint.
  - default: click sound.
- `action_btn_settings()`: maps user data `1..8` to settings button indices
  and user data `10` to back.
- `action_btn_slider()`: calls `UiSliderHost_HandleButtonEvent()`.
- `action_slbrightnessupdate()`: calls `UiSliderHost_HandleSliderEvent()`,
  otherwise applies brightness from the slider.
- `action_slupdate()`: calls `UiSliderHost_HandleSliderEvent()`.

Add helper `find_slider_target()` so slider events still work when the LVGL
event target is a container that owns the actual slider child.

## Application Context

### `app_context.c/h`

This is the single source of truth for UI-visible state. It must have no
hardware dependencies.

Define:

```c
typedef enum {
    PROCESS_STOPPED = 0,
    PROCESS_STARTING,
    PROCESS_RUNNING,
    PROCESS_PAUSED,
    PROCESS_WARNING,
    PROCESS_ALARM,
    PROCESS_STATE_COUNT
} process_state_t;

typedef enum {
    SENSOR_OK = 0,
    SENSOR_DISCONNECTED,
    SENSOR_OUT_OF_RANGE,
    SENSOR_ERROR
} sensor_status_t;

typedef enum {
    OP_MODE_MANUAL = 0,
    OP_MODE_AUTOMATIC,
    OP_MODE_HARDWARE_TEST,
    OP_MODE_CALIBRATION,
    OP_MODE_DEMONSTRATION,
    OP_MODE_SERVICE,
    OP_MODE_COUNT
} app_op_mode_t;
```

Store numeric process values in tenths (`x10`):

- current temperature
- temperature setpoint
- min/max clamps
- warning threshold
- alarm threshold

Defaults:

- min: `0`
- max: `600`
- setpoint: `250`
- warning: `450`
- alarm: `550`
- process state: `PROCESS_STOPPED`
- sensor status: `SENSOR_OK`
- selected mode: `OP_MODE_MANUAL`
- selected language: English index `0`
- RGB target: blue (`0, 0, 255`)

Provide:

- `AppContext_Init()`
- `AppContext_Snapshot()`
- getters for process state, simulated sensor error, op mode, temperature
  value/setpoint/min/max/warning/alarm.
- setters for process state, sensor status, simulated sensor error, op mode,
  language, temperature value, temperature setpoint, RGB target.

Clamp temperature setpoint writes to min/max.

## Process Logic

### `app_process.c/h`

This module owns:

- process state transitions
- temperature queue draining
- simulator temperature generation
- warning/alarm evaluation
- RGB color policy
- setpoint increment/decrement
- mode selection
- simulated sensor error

Public API:

```c
#define APP_PROCESS_TEMPERATURE_STEP_X10 5

void AppProcess_Init(void);
void AppProcess_Tick(void);
void AppProcess_Start(void);
void AppProcess_Stop(void);
bool AppProcess_IncTemperatureSetpoint(void);
bool AppProcess_DecTemperatureSetpoint(void);
void AppProcess_SelectMode(app_op_mode_t mode);
void AppProcess_SimulateSensorError(void);
void AppProcess_ClearSensorError(void);
void AppProcess_SetRgbOverride(uint8_t r, uint8_t g, uint8_t b);
```

Guard firmware dependencies:

```c
#ifndef EEZ_LVGL_SIMULATOR
#include "cmsis_os2.h"
#include "bsp_led.h"
#include "svc_power_state.h"
#include "svc_temperature_monitor.h"
#else
#include "lvgl/lvgl.h"
#endif
```

RGB policy:

- stopped: blue `0x0000FF`
- starting: cyan `0x00FFFF`
- running: green `0x00FF00`
- paused: white `0xFFFFFF`
- warning: yellow `0xFFFF00`
- alarm: red `0xFF0000`
- service mode override: purple `0x800080`
- default RGB intensity: `60%`

Firmware behavior:

- Drain `SvcTemperatureMonitor_GetQueue()` with `osMessageQueueGet(..., 0)`.
- Use newest sample.
- Convert millidegrees C to x10 using `mdeg / 100`.
- Clamp to app context temperature min/max.
- Set sensor status when alarm or overtemperature flags arrive.
- Drive RGB through `BspRgb_SetColorHex()` only when
  `SvcPowerState_GetMode() == SVC_POWER_STATE_ON`.

Simulator behavior:

- Do not include CMSIS or service headers.
- Generate a slow deterministic triangle wave around the setpoint:
  use `lv_tick_get()`, period around 8000 ms, swing about +/- 4.0 C.
- When the setpoint changes, shift the simulated current value by the setpoint
  delta so the UI feels responsive.

State transitions:

- Start from stopped: push log, play start feedback, transition STARTING then
  RUNNING.
- Stop from any non-stopped state: push log, play stop feedback, transition
  STOPPED.
- Warning threshold: when running and temperature reaches warning threshold,
  push warning log, play warning, transition WARNING.
- Alarm threshold: when temperature reaches alarm threshold, push alarm log,
  play error, transition ALARM.
- Recovery: when value drops below warning threshold from WARNING or ALARM,
  transition RUNNING.

## UI Binding

### `app_ui_binding.c/h`

This is the only file that pushes `app_context` values into generated widgets.

Run it once per frame after `AppProcess_Tick()` and after `ui_tick()`.

Responsibilities:

- Snapshot `app_context_t`.
- Format x10 values as whole-number strings for the current UI.
- Update `vars.c` variables:
  - `set_var_display_temperature()`
  - `set_var_display_temperature_setpoint()`
  - `set_var_display_status_running()`
- Update visible labels directly:
  - `objects.temperature_actual`
  - `objects.temperature_set`
  - `objects.txt_messagebox`
- Update `objects.ledstatus` color and brightness from RGB target.
- Keep start/stop button `LV_STATE_CHECKED` synchronized with process state.
- Watch `Languages_GetRevision()` so translated text repaints immediately.

Cache last pushed values to avoid rewriting widgets every frame.

## Alarm Log

### `app_alarm_log.c/h`

Implement a fixed ring buffer:

- capacity: `APP_ALARM_LOG_CAPACITY 32`
- entries store timestamp, severity, text key, optional value, and value flag.
- severities: info, warning, alarm.
- push overwrites oldest entry when full.
- snapshot returns newest-first order.
- revision increments on every push.

Timestamp guard:

```c
#ifndef EEZ_LVGL_SIMULATOR
#include "svc_time_monitor.h"
#else
#include "lvgl/lvgl.h"
#endif
```

Firmware timestamp:

```c
SVC_Time_GetCachedEpoch()
```

Simulator timestamp:

```c
(uint32_t)lv_tick_get()
```

## Audio Feedback

### `ui_audio_player.h`

Firmware helper around `SvcAudio_PlayFlash()`.

Include:

```c
#include "ui_hw_compat.h"
#include "audio/ui_audio.h"
```

Provide:

- `UiAudio_PlayRelative(asset, relative_volume_pct, priority)`
- `UiAudio_PlayAdjustment(bool increase)`
- `UiAudio_PlayClick()`
- `UiAudio_PlaySelect()`
- `UiAudio_PlayBack()`

Use relative volumes:

- adjustment increase/decrease: `10`
- click: `10`
- select: `10`
- back: `10`
- priority: `120`

### `app_audio_feedback.h`

Map logical UI events to audio helpers:

- click -> `UiAudio_PlayClick()`
- confirm -> `UiAudio_PlaySelect()`
- back -> `UiAudio_PlayBack()`
- warning -> gong asset, firmware only
- error -> gong asset, firmware only
- start -> adjustment increase
- stop -> adjustment decrease

Guard direct audio asset access:

```c
#ifndef EEZ_LVGL_SIMULATOR
#include "ui_audio_player.h"
#include "audio/ui_audio.h"
#endif
```

In simulator builds, warning/error should do nothing and start/stop should call
the no-op `UiAudio_PlayAdjustment()` shim.

## Languages

### `languages.c/h`

Define:

```c
typedef enum {
    UI_LANGUAGE_ENGLISH = 0,
    UI_LANGUAGE_PORTUGUESE,
    UI_LANGUAGE_SPANISH,
    UI_LANGUAGE_RUSSIAN,
    UI_LANGUAGE_GERMAN,
    UI_LANGUAGE_COUNT
} ui_language_t;
```

Implement:

- `Languages_Translate(const char *key)`
- `Languages_SetLanguage(ui_language_t language)`
- `Languages_GetLanguage()`
- `Languages_GetRevision()`

Text map must include settings/menu keys, state labels, and alarm/log keys:

- settings, parameters, language, operating profile
- brightness, audio volume, date/time, blank, about
- restricted access, restricted, alarms, apply, about title
- English/Portuguese/Spanish/Russian/German language labels
- stopped, starting, running, paused, warning, alarm
- log messages for language changed, mode changed, temperature warning/limit,
  process started/stopped, simulated sensor error, sensor error cleared,
  setpoint changed
- `TEMPERATURE`

Unknown keys return the key itself.

Increment the language revision only when the language actually changes.

## Settings Menu

### `settingsmenu.c/h`

Implement an eight-button menu renderer for `objects.settingscreen`.

Header must define:

- `MENU_BUTTON_COUNT 8`
- button indices `SETTINGSMENU_BUTTON_INDEX_1` through `_8`
- `UiSliderHost` struct and callbacks
- lifecycle/navigation functions
- optional detail hooks
- slider host functions

Menu item model:

```c
typedef enum {
    SETTINGSMENU_ITEM_EMPTY = 0,
    SETTINGSMENU_ITEM_SUBMENU,
    SETTINGSMENU_ITEM_ACTION
} settingsmenu_item_type_t;

typedef struct menu_node_t menu_node_t;

typedef struct {
    const char *text_key;
    settingsmenu_item_type_t type;
    const menu_node_t *submenu;
    void (*action)(void);
    bool selectable;
    uint32_t selection_value;
} menu_item_t;

struct menu_node_t {
    const char *title_key;
    const menu_node_t *parent;
    menu_item_t items[MENU_BUTTON_COUNT];
    bool (*is_selected)(uint32_t selection_value);
    void (*activate_selection)(uint32_t selection_value, bool currently_selected);
};
```

Menu tree:

- Settings root:
  - Language
  - Display Brightness
  - Date and Time
  - Audio Volume
  - Restricted Access
  - Alarms
  - empty
  - empty
- Language:
  - English
  - Portuguese
  - Spanish
  - Russian
  - German
  - empty
  - empty
  - empty
- Parameters root:
  - Operating Profile
  - Blank
  - Audio Volume
  - empty x5
- Operating Profile:
  - dynamic selectable options from app operation modes.

Navigation:

- `SettingsMenu_Init()` initializes current menu to settings root, sidebar to
  settings, initializes operating profile node, and refreshes.
- `SettingsMenu_OpenRoot()` opens settings root.
- `ParametersMenu_OpenRoot()` opens parameters root.
- `SettingsMenu_EnterRestricted()` opens the restricted submenu after password.
- `SettingsMenu_HandleButton(index)` handles empty/submenu/action/selectable
  entries.
- `SettingsMenu_Back()` returns to parent or root.
- `SettingsMenu_Refresh()` writes translated labels to `objects.lbsettingsN`,
  shows/hides button objects, applies selected style, and updates title.
- `SettingsMenu_Tick()` calls active detail panel ticks.

Detail hooks:

- `SettingsMenu_OnEnterDisplayBrightness()`
- `SettingsMenu_OnEnterDateAndTime()`
- `SettingsMenu_OnEnterAudioVolume()`
- `SettingsMenu_OnEnterRestrictedAccess()`
- `SettingsMenu_OnEnterBlank()`
- `SettingsMenu_OnEnterAbout()`
- `SettingsMenu_OnEnterAlarmLog()`
- `ParametersMenu_OnEnterAudioVolume()`

Provide weak no-op definitions in `settingsmenu.c` so detail modules can
override by defining strong functions.

### Slider Host

Implement reusable `UiSliderHost` for brightness and audio volume.

Behavior:

- `UiSliderHost_Init()` stores min/max/step/get/set/context.
- `UiSliderHost_Create()` creates a container at a supplied x/y on a parent,
  creates a slider and plus/minus image buttons, stores object pointers, and
  syncs value.
- `UiSliderHost_Destroy()` deletes the container and clears pointers.
- `UiSliderHost_Sync()` reads value from `get_value`, clamps, and updates the
  LVGL slider while `sync_in_progress` is true.
- `UiSliderHost_HandleSliderEvent()` handles value changes and calls setter.
- `UiSliderHost_HandleButtonEvent()` handles plus/minus button presses.

Style dynamic slider pieces by calling:

- `UiTheme_StyleSlider()`
- `UiTheme_StyleSliderholder()`
- `UiTheme_StyleSliderPlusMinusButton()`

## Brightness And Audio Volume

### `ui_brightness.c`

This module owns dynamic slider panels for:

- display brightness
- audio volume

Include `ui_hw_compat.h` so the same file works on firmware and simulator.

Brightness constants:

- min: `20`
- max: `100`
- step: `5`
- default: `80`

Volume constants:

- min: `0`
- max: `100`
- step: `5`

Behavior:

- Brightness uses `BspLed_SetBacklight()` through `ui_hw_compat.h`.
- Volume uses `SvcAudio_GetSongVolumePct()` and
  `SvcAudio_SetSongVolumePct()` through `ui_hw_compat.h`.
- Slider widgets are created when entering the corresponding menu item.
- Widgets are destroyed from `SettingsMenu_LeaveScreen()`.
- `UiBrightness_OnThemeChange()` restyles active slider widgets.
- `SettingsMenu_Tick()` keeps active sliders synchronized.

## Date And Time Panel

### `ui_datetime.c`

This module shows the generated datetime user widget on `objects.settingscreen`.

It must use `ui_hw_compat.h` for `Time_GetDateTime()` and
`Time_SetDateTime()`.

Firmware backend:

- `drv_time` real RTC through `ui_hw_compat.h`.

Simulator backend:

- static date/time storage in `ui_hw_compat.h`.

Behavior:

- Create `objects.datetime` with `create_user_widget_datetime(container, 69)`
  if it does not exist.
- Reparent it to `objects.settingscreen` if needed.
- Place it at `x=137`, `y=112`, `w=620`, `h=256`.
- Use calendar child `objects.datetime__wgcalendar`.
- Use hour roller `objects.datetime__obj12`.
- Minute and second rollers are children `2` and `3` of `objects.datetime`.
- On enter, load current time into calendar and rollers.
- On Apply, commit widget date/time to `Time_SetDateTime()`, play confirm,
  leave screen, back out to settings root, and load settings screen.
- `UiDatetime_Tick()` calls `tick_user_widget_datetime(69)` while active.

## Restricted Access Panel

### `ui_restricted.c`

This module shows the generated numpad widget on `objects.settingscreen`.

Behavior:

- Password string is `"2705"`.
- Input buffer max is `7`.
- Create `objects.numpad` with `create_user_widget_numpad(container, 43)` if
  it does not exist.
- Place it at `x=311`, `y=112`, `w=179`, `h=350`.
- Wire `LV_EVENT_CLICKED` callbacks to keys `0..9`, delete, and OK.
- Store small integer user data as `uintptr_t` offset by one so digit zero is
  not NULL.
- Display typed digits as `*` in `objects.numpad__keypadinput`.
- Set `objects.numpad__obj10` text to `<` for backspace.
- Correct password: clear buffer, confirm feedback, leave screen, enter
  restricted submenu.
- Wrong password: clear buffer, error feedback, leave screen, back to root.
- Delete on empty buffer: cancel/back.
- On leave, remove every callback added by this module so re-entry does not
  stack duplicate handlers.

## About And Alarms Panels

### `ui_about.c`

Create a small information card on settings screen:

- position: `x=196`, `y=170`, `w=560`, `h=280`
- title uses `TXT_ABOUT_TITLE`
- body mentions LVGL, EEZ Studio, AI, STM32U5G9J-DK2, 800x480 display, and
  simulator review caveat
- create on enter, delete on leave

### `ui_alarms.c`

Render the `AppAlarm` ring buffer:

- position: `x=196`, `y=170`, `w=560`, `h=280`
- up to 12 visible rows
- refresh when `AppAlarm_GetRevision()` changes
- also refresh when `Languages_GetRevision()` changes
- format timestamps as `HH:MM:SS`
- if timestamp looks like RTC epoch seconds, use modulo one day
- if timestamp looks like simulator milliseconds, divide by 1000 first
- severity labels: `INFO`, `WARN`, `ALRM`
- severity colors: muted, yellow, red

## Topbar Clock

### `ui_topbar_clock.c/h`

Create a persistent label on `lv_layer_top()` so it survives screen changes.

Behavior:

- Position: `x=376`, `y=0`
- Font: `ui_font_source_sans_sb_30`
- Transparent background
- Not clickable
- Update once per second
- Format: `DD/MM/YYYY HH:MM:SS`

Simulator guard:

- Use `Time_GetDateTime()` once to initialize a local simulated clock.
- Advance it by one second on each tick.
- Include leap-year-aware February handling.

Firmware:

- Call `Time_GetDateTime()` each update.

Theme:

- `UiTopbarClock_OnThemeChange(bool dark)` sets white text in dark mode and
  black text in light mode.

## Main Button Rebinding

### `ui_main_buttons.c/h`

The generated main setpoint buttons fire once on press. This module replaces
that with press-and-hold repeat behavior.

Behavior:

- Call `UiMainButtons_Init()` after `ui_init()`.
- Remove generated `action_btn_main` callback from
  `objects.set_temperature_minus` and `objects.set_temperature_plus`.
- Add an `LV_EVENT_ALL` callback that:
  - on press, applies one step and starts a repeat timer
  - repeats every `250 ms`
  - stops on release or press lost
- Temperature minus uses user data `3`.
- Temperature plus uses user data `4`.
- Use `AppProcess_DecTemperatureSetpoint()` and
  `AppProcess_IncTemperatureSetpoint()`.
- Play adjustment audio when the value changes.
- Play a click when a limit is hit.
- Add sidebar press audio callbacks to home, parameter, and settings buttons
  without replacing generated navigation callbacks.

Include `ui_hw_compat.h` so the audio helpers are stubs in simulator builds.

## Theme System

### `ui_theme.c/h`

Implement a two-theme UI layer.

State:

- `static bool s_dark`

Public API:

- `bool UiTheme_IsDark(void)`
- `void UiTheme_Init(void)`
- `void UiTheme_Apply(bool dark)`
- `void UiTheme_StyleSlider(lv_obj_t *slider)`
- `void UiTheme_StyleSliderholder(lv_obj_t *image)`
- `void UiTheme_StyleSliderPlusMinusButton(lv_obj_t *btn, bool is_plus)`

Theme colors:

- light bg: `0xECECEC`
- dark bg: `0x161616`
- dark widget bg: `0x000000`
- strong light text: `0x000000`
- strong dark text: `0xFFFFFF`
- muted light text: `0x414141`
- muted dark text: `0xBEBEBE`
- dark slider track: `0x2C2C2C`
- light slider track: `0xD0D0D0`
- dark slider indicator: `0xFFFFFF`
- light slider indicator: `0x2C2C2C`

Theme application must update:

- screen backgrounds
- main background image/recolor
- strong labels
- muted settings labels
- sidebar imagebutton sources
- temperature plus/minus imagebutton sources
- generated slider imagebutton sources
- close button recolor
- generated slider track and holder image
- calendar and roller colors
- active brightness/volume slider hosts
- current settings menu button assets
- persistent topbar clock

`UiTheme_Init()` should:

- apply light theme by default
- clear checked state on `objects.leftsidebar__modeselect`
- add `LV_EVENT_VALUE_CHANGED` callback so the switch toggles dark/light mode

## Asset Accessors

### `ui_assets_pack.c/h`

Declare every converted dark/light asset as an `extern const lv_image_dsc_t`.
The expected symbol naming pattern is:

```text
ui_img_<theme>_<component>_<state>
```

Examples:

- `ui_img_dark_btn_plus_released`
- `ui_img_light_sidebar_settings_selected`
- `ui_img_dark_status_red_error`

### `ui_assets.c/h`

Define:

```c
typedef enum {
    UI_THEME_DARK = 0,
    UI_THEME_LIGHT
} ui_theme_t;
```

For each accessor, select dark/light symbol with:

```c
#define UI_ASSET_SELECT(theme, dark_symbol, light_symbol) \
    ((theme) == UI_THEME_LIGHT ? &(light_symbol) : &(dark_symbol))
```

Provide accessors for:

- status green/yellow/red/blue/gray
- progress track and fill states
- arc track and fill states
- plus/minus released/pressed/disabled
- start/stop action button states
- menu box states
- sidebar main/settings/info states

`ui_asset_bg_main()` may return `NULL` if the final UI uses the EEZ-generated
background image directly through `ui_theme.c`.

## Audio Assets

### `audio/ui_audio.c/h`

Define:

```c
typedef struct {
    const int16_t *samples;
    uint32_t sample_count;
} UiAudioAsset;
```

Export:

- `ui_audio_back`
- `ui_audio_click`
- `ui_audio_decrease`
- `ui_audio_gong`
- `ui_audio_increase`
- `ui_audio_poweroff`
- `ui_audio_poweron`
- `ui_audio_select`

Each audio header should contain a `const int16_t[]` PCM sample array and any
metadata needed to compute sample count.

## Images And Fonts

Generated image and font C files should be LVGL-version tolerant:

- Use `__has_include("lvgl.h")` to decide whether to define
  `LV_LVGL_H_INCLUDE_SIMPLE`.
- Include either `"lvgl.h"` or `"lvgl/lvgl.h"`.
- Guard image descriptor attributes with `#ifndef LV_ATTRIBUTE_MEM_ALIGN` and
  `#ifndef LV_ATTRIBUTE_IMG_*`.
- Guard font descriptors with `#ifndef UI_FONT_*`.
- Include LVGL version conditionals emitted by the LVGL font/image converter.

Fonts must cover:

```text
32-126,160-255,1024-1279,8211-8212,8220-8221,8230,8364
```

## Implementation Order For An Agent

1. Open `EmbarcadosUI.eez-project` in EEZ Studio and make the generated-surface
   changes listed in "Pinpoint EEZ Studio Generated Changes".
2. Generate/export the EEZ Studio code into `Application/ui`.
3. Verify generated `screens.h` exposes the required screen IDs, object names,
   and user widget create/tick functions.
4. Verify generated `ui.c` includes the EEZ Studio template behavior for screen
   loading, overlay host, sidebar reparenting, and `ui_init()/ui_tick()`.
5. Verify generated `vars.h` exposes the required EEZ variables, then maintain
   the app-owned `vars.c` backing storage, settings aliases, date/time variable
   backing, and fixed-point helpers.
6. Create `ui_hw_compat.h` before writing any module that touches hardware-like
   APIs.
7. Add `languages.c/h`.
8. Add `app_context.c/h`.
9. Add `app_alarm_log.c/h`.
10. Add `app_audio_feedback.h` and `ui_audio_player.h`.
11. Add `app_process.c/h`.
12. Add `app_ui_binding.c/h`.
13. Add `settingsmenu.c/h` and the slider host.
14. Add detail modules: brightness, datetime, restricted, about, alarms.
15. Add `ui_topbar_clock.c/h`.
16. Add `ui_main_buttons.c/h`.
17. Add `ui_theme.c/h`.
18. Add asset accessors and audio descriptors.
19. Wire the firmware LVGL task initialization and per-frame order.
20. Build firmware without `EEZ_LVGL_SIMULATOR`.
21. Build or run EEZ simulator with `-DEEZ_LVGL_SIMULATOR`.

## Guard Checklist

Before considering the implementation complete, run these checks:

- `EEZ_LVGL_SIMULATOR` build includes no HAL/BSP/FreeRTOS/service headers except
  through guarded branches.
- All UI files that call audio/backlight/time helpers include `ui_hw_compat.h`.
- `app_process.c` has guarded firmware queue/RGB code and simulator ramp code.
- `app_alarm_log.c` uses RTC cache on firmware and `lv_tick_get()` on simulator.
- `ui_datetime.c` is identical across builds because time functions are shimmed.
- `ui_topbar_clock.c` advances a local clock in simulator and reads RTC on
  firmware.
- `app_audio_feedback.h` does not reference real audio assets in simulator.
- Re-entering restricted/date/time/detail panels does not stack duplicate event
  callbacks.
- `SettingsMenu_LeaveScreen()` tears down every active dynamic detail panel.
- `AppUi_PushToWidgets()` is called after `ui_tick()`.

## Acceptance Criteria

The implemented `Application/ui` is correct when:

- Firmware build links with real services and BSP.
- Simulator build links with `-DEEZ_LVGL_SIMULATOR` and no target-only
  dependencies.
- Main screen shows live temperature, setpoint, state text, RGB status, and
  start/stop state.
- Temperature setpoint buttons support press-and-hold repeat.
- Sidebar navigation works and plays feedback where available.
- Settings and Parameters menus render translated labels and selected states.
- Language switching immediately refreshes visible UI text.
- Brightness slider drives backlight on firmware and is harmless in simulator.
- Audio volume slider drives audio service on firmware and is harmless in
  simulator.
- Date/time panel reads/writes RTC on firmware and local static time on
  simulator.
- Restricted access panel gates the restricted menu and cleans callbacks on
  leave.
- Alarm panel updates only when log revision or language revision changes.
- Theme switch updates screens, labels, images, sliders, clock, and menu assets.
- No UI module directly depends on target services without an
  `EEZ_LVGL_SIMULATOR` guard or `ui_hw_compat.h`.

## Reusable Prompt

Use this prompt when asking an agent to implement the UI layer from scratch:

```text
Implement the complete Application/ui layer from scratch for an STM32U5G9J-DK2
LVGL/EEZ demo. The UI must build both for firmware and for the EEZ Studio desktop
simulator.

Use `EEZ_LVGL_SIMULATOR` as the only simulator macro. Create `ui_hw_compat.h`
as the central compatibility shim. In simulator builds it must provide static
inline stubs for SvcAudio_PlayFlash, SvcAudio_SetSongVolumePct,
SvcAudio_GetSongVolumePct, BspLed_SetBacklight, UiAudio_PlayClick,
UiAudio_PlaySelect, UiAudio_PlayBack, UiAudio_PlayAdjustment, Time_GetDateTime,
and Time_SetDateTime. In firmware builds it must include bsp_led.h,
svc_audio.h, ui_audio_player.h, and drv_time.h.

Make generated-file changes in EEZ Studio, not by hand-editing the exported C.
Open EmbarcadosUI.eez-project, configure the screens, user widgets, object
names, action names, user data, variables, assets, fonts, and generated ui.c
template, then generate/export Application/ui. The generated screens.h must
expose screen IDs MAINSCREEN, COMMONSCREEN, SETTINGSCREEN, WIDGETSCREEN,
OVERLAYSCREEN, the required objects for main screen, sidebar, settings buttons,
slider widget, numpad widget, and datetime widget. The generated ui.c template
must provide loadScreen, loadScreenImmediate, showOverlayHostScreen, ui_init,
and ui_tick, while reparenting the sidebar to lv_layer_top before screen loads.

Implement app_context as hardware-free central state. Implement app_process as
the only UI module that drains the firmware temperature queue and drives RGB,
guarded by EEZ_LVGL_SIMULATOR; in simulator builds generate a deterministic
temperature ramp using lv_tick_get. Implement app_ui_binding as the per-frame
state-to-widget bridge called after ui_tick. Implement app_alarm_log as a
32-entry ring buffer using SVC_Time_GetCachedEpoch on firmware and lv_tick_get
on simulator.

Implement settingsmenu as an eight-button translated menu tree with Settings
root, Language, Display Brightness, Date and Time, Audio Volume, Restricted
Access, Alarms, Parameters root, Operating Profile, Blank, and Parameters Audio
Volume. Provide weak no-op detail hooks and strong overrides in ui_brightness,
ui_datetime, ui_restricted, ui_about, and ui_alarms. Implement UiSliderHost for
dynamic brightness and audio-volume sliders.

Implement ui_brightness, ui_datetime, ui_restricted, ui_about, ui_alarms,
ui_topbar_clock, ui_main_buttons, ui_theme, ui_assets, ui_assets_pack,
ui_audio_player, app_audio_feedback, languages, and vars according to the
contracts in .claude/implementations/ui_application.md. Keep all target-only
dependencies behind EEZ_LVGL_SIMULATOR guards or ui_hw_compat.h. Build both
firmware and simulator variants and fix missing symbols without weakening the
guard boundary.
```
