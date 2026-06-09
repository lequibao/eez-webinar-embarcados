# Codex Agent Task — LVGL 800x480 Demo UI Asset Pack With Dark and Light Theme Support

## 1. Objective

Create or prepare the project structure, prompts, naming rules, and LVGL integration layer for a modern embedded touchscreen demo UI.

The UI targets:

- Display: 7 inch touchscreen
- Resolution: 800x480 px
- Color format: RGB565
- UI framework: LVGL
- Intended demo style: modern industrial embedded HMI
- Theme support:
  - Dark theme
  - Light / white theme

The demo UI shall contain:

- Main screen
- Settings screen
- Info screen
- Always-visible sidebar with 3 navigation buttons
- Main screen widgets:
  - Round color status marker
  - Progress bar
  - Arc indicator
  - Two setpoint control groups
  - Two pairs of increase/decrease buttons
  - Start button that changes to Stop
- Menu button boxes with empty center area for text overlays
- Pressed and released asset states for all buttons
- Selected and disabled states where required

This document is intended to be loaded directly into a coding agent. The agent must inspect the existing project before modifying files.

---

## 2. Non-Negotiable Constraints

The agent must obey these constraints:

1. Do not break existing EEZ Studio generated files.
2. Do not hardcode screen text inside image assets.
3. Do not bake labels such as `START`, `STOP`, `MAIN`, `SETTINGS`, or `INFO` into PNG assets.
4. All dynamic labels must remain rendered by LVGL.
5. All assets must support both dark and light themes.
6. Both themes must use identical:
   - Asset dimensions
   - Transparent regions
   - Layout positions
   - File names
   - Widget geometry
7. Only colors, shadows, highlights, and contrast may change between dark and light themes.
8. Keep RGB565 limitations in mind:
   - Avoid extremely subtle gradients.
   - Avoid low contrast boundaries.
   - Avoid thin 1 px decorative details when not necessary.
   - Prefer strong, clean color separation.
9. Use native LVGL widgets for dynamic values where practical:
   - Progress value
   - Arc value
   - Setpoint numbers
   - Button text
   - Translated text
10. Use image assets mainly for:
   - Backgrounds
   - Button skins
   - Sidebar icon buttons
   - Decorative marker
   - Menu button box skins

---

## 3. Expected Final Result

The agent should produce or prepare:

```text
assets/
├── dark/
│   ├── bg_main_800x480.png
│   ├── status_green_normal.png
│   ├── status_yellow_warning.png
│   ├── status_red_error.png
│   ├── status_blue_idle.png
│   ├── status_gray_disabled.png
│   ├── progress_track.png
│   ├── progress_fill_normal.png
│   ├── progress_fill_warning.png
│   ├── progress_fill_error.png
│   ├── progress_fill_disabled.png
│   ├── arc_track.png
│   ├── arc_fill_normal.png
│   ├── arc_fill_warning.png
│   ├── arc_fill_error.png
│   ├── arc_fill_disabled.png
│   ├── btn_plus_released.png
│   ├── btn_plus_pressed.png
│   ├── btn_plus_disabled.png
│   ├── btn_minus_released.png
│   ├── btn_minus_pressed.png
│   ├── btn_minus_disabled.png
│   ├── btn_action_start_released.png
│   ├── btn_action_start_pressed.png
│   ├── btn_action_stop_released.png
│   ├── btn_action_stop_pressed.png
│   ├── btn_action_disabled.png
│   ├── menu_box_released.png
│   ├── menu_box_pressed.png
│   ├── menu_box_selected.png
│   ├── menu_box_disabled.png
│   ├── sidebar_main_released.png
│   ├── sidebar_main_pressed.png
│   ├── sidebar_main_selected.png
│   ├── sidebar_main_disabled.png
│   ├── sidebar_settings_released.png
│   ├── sidebar_settings_pressed.png
│   ├── sidebar_settings_selected.png
│   ├── sidebar_settings_disabled.png
│   ├── sidebar_info_released.png
│   ├── sidebar_info_pressed.png
│   ├── sidebar_info_selected.png
│   └── sidebar_info_disabled.png
│
└── light/
    ├── bg_main_800x480.png
    ├── status_green_normal.png
    ├── status_yellow_warning.png
    ├── status_red_error.png
    ├── status_blue_idle.png
    ├── status_gray_disabled.png
    ├── progress_track.png
    ├── progress_fill_normal.png
    ├── progress_fill_warning.png
    ├── progress_fill_error.png
    ├── progress_fill_disabled.png
    ├── arc_track.png
    ├── arc_fill_normal.png
    ├── arc_fill_warning.png
    ├── arc_fill_error.png
    ├── arc_fill_disabled.png
    ├── btn_plus_released.png
    ├── btn_plus_pressed.png
    ├── btn_plus_disabled.png
    ├── btn_minus_released.png
    ├── btn_minus_pressed.png
    ├── btn_minus_disabled.png
    ├── btn_action_start_released.png
    ├── btn_action_start_pressed.png
    ├── btn_action_stop_released.png
    ├── btn_action_stop_pressed.png
    ├── btn_action_disabled.png
    ├── menu_box_released.png
    ├── menu_box_pressed.png
    ├── menu_box_selected.png
    ├── menu_box_disabled.png
    ├── sidebar_main_released.png
    ├── sidebar_main_pressed.png
    ├── sidebar_main_selected.png
    ├── sidebar_main_disabled.png
    ├── sidebar_settings_released.png
    ├── sidebar_settings_pressed.png
    ├── sidebar_settings_selected.png
    ├── sidebar_settings_disabled.png
    ├── sidebar_info_released.png
    ├── sidebar_info_pressed.png
    ├── sidebar_info_selected.png
    └── sidebar_info_disabled.png
```

If the project already has an asset folder convention, adapt to the existing convention but preserve the logical structure.

---

## 4. Theme Visual Direction

### 4.1 Dark Theme Palette Direction

Use this direction for dark theme assets and LVGL styles:

```text
Background: #101418
Panel:      #181E24
Button:     #202832
Button Hi:  #2A3440
Border:     #34404C
Accent:     #2F80ED
Normal:     #20C997
Warning:    #FFC857
Error:      #FF4D4F
Idle/Info:  #3BA7FF
Disabled:   #4A4F55
Text:       #F2F5F8
Muted Text: #A7B0BA
```

Dark theme style:

- Charcoal / graphite base
- Blue-gray panels
- Clear contrast between widgets and background
- Soft but visible shadows
- Subtle top highlights
- Selected state may use blue/cyan border or background glow
- Disabled state must be visibly inactive but still readable

### 4.2 Light / White Theme Palette Direction

Use this direction for light theme assets and LVGL styles:

```text
Background: #F5F7FA
Panel:      #FFFFFF
Button:     #F0F3F7
Button Hi:  #FFFFFF
Border:     #CBD3DD
Accent:     #2563EB
Normal:     #16A34A
Warning:    #D97706
Error:      #DC2626
Idle/Info:  #2563EB
Disabled:   #D1D5DB
Text:       #111827
Muted Text: #5B6472
```

Light theme style:

- White / off-white background
- Soft gray borders
- Visible card separation
- Avoid pure white buttons on pure white background without borders
- Soft gray shadows
- Active colors must remain saturated enough for readability
- Disabled state must be pale gray but distinguishable

---

## 5. Asset Generation Master Prompt

Use the following prompt as the master prompt when generating visual assets.

```text
Create a complete graphical UI asset pack for a modern embedded LVGL touchscreen interface.

Target:
- 7 inch touchscreen
- 800x480 px resolution
- RGB565 color format
- LVGL UI framework
- Modern industrial embedded HMI style
- Premium, clean, minimal, professional
- Two themes required: dark theme and light / white theme

General rules:
- Generate separate assets for dark and light theme.
- Use the same geometry, transparent regions, and dimensions for both themes.
- Do not include text, numbers, brand names, logos, or watermarks.
- Leave clean empty areas for LVGL dynamic text overlays.
- Use rounded corners, subtle borders, clear depth, and consistent lighting.
- Use RGB565-friendly colors and avoid extremely subtle gradients.
- Avoid noisy textures and photorealistic details.
- Avoid thin decorative lines that may disappear on RGB565.
- All button assets must include released and pressed states.
- Menu and sidebar buttons must also include selected and disabled states.
- Output all assets as PNG.
- Use transparent background for individual UI components.
- Use full 800x480 image only for screen backgrounds.
```

---

## 6. Negative Prompt for All Image Generation

Use this negative prompt for every generated asset:

```text
Do not include text, numbers, brand names, logos, watermarks, photorealistic textures, excessive glow, noisy background, low contrast elements, tiny details, overly thin lines, skeuomorphic old-style buttons, Windows 95 style, smartphone app style, futuristic sci-fi clutter, gradients too subtle for RGB565, unreadable symbols, cropped elements, inconsistent lighting, inconsistent corner radius, inconsistent icon style, embedded labels, fake UI text.
```

---

## 7. Asset-Specific Prompts

### 7.1 Main Screen Background

Generate one background per theme.

```text
Generate a full-screen background for a modern embedded LVGL touchscreen demo.

Target:
- Size: 800x480 px
- Theme: [dark theme / light theme]
- RGB565-friendly
- Industrial embedded HMI style
- No text
- No logos

Layout requirements:
- Always-visible vertical sidebar area for navigation.
- Main content area for status, controls, and indicators.
- Space for a round status marker.
- Space for a horizontal progress bar.
- Space for an arc indicator.
- Space for two setpoint control groups.
- Space for a large start/stop action button.
- Use subtle panels, separators, and depth.
- Keep the design clean and not visually crowded.
```

Output:

```text
dark/bg_main_800x480.png
light/bg_main_800x480.png
```

---

### 7.2 Round Status Marker

Generate one marker per state and per theme.

```text
Generate a circular status indicator asset for a modern LVGL embedded interface.

Target:
- Size: 64x64 px
- Transparent background
- Theme: [dark theme / light theme]
- RGB565-friendly
- No text
- No numbers

Visual requirements:
- Circular LED-like indicator.
- Subtle inner highlight.
- Subtle outer glow.
- Clean edge.
- Must remain readable on both dark and light backgrounds.
```

States:

```text
green_normal
yellow_warning
red_error
blue_idle
gray_disabled
```

Output examples:

```text
dark/status_green_normal.png
light/status_green_normal.png
```

---

### 7.3 Progress Bar

Generate progress track and fill assets.

```text
Generate horizontal progress bar assets for a modern LVGL embedded interface.

Target:
- Size: 300x32 px
- Transparent background
- Theme: [dark theme / light theme]
- RGB565-friendly
- No text
- No numbers

Visual requirements:
- Rounded track.
- Rounded fill.
- Separate track and fill assets.
- Fill asset must be usable with dynamic clipping or scaling.
- Clean contrast between track and fill.
```

Track output:

```text
dark/progress_track.png
light/progress_track.png
```

Fill states:

```text
progress_fill_normal
progress_fill_warning
progress_fill_error
progress_fill_disabled
```

---

### 7.4 Arc Indicator

Generate arc track and fill assets.

```text
Generate circular arc gauge assets for a modern LVGL embedded interface.

Target:
- Size: 180x180 px or 220x220 px
- Transparent background
- Theme: [dark theme / light theme]
- RGB565-friendly
- No text
- No numbers

Visual requirements:
- 270-degree arc gauge or semicircular arc gauge.
- Separate empty track and active fill.
- Center area must remain empty for LVGL dynamic value text.
- Track must be visible but not dominant.
- Fill must be strong and readable.
```

Track output:

```text
dark/arc_track.png
light/arc_track.png
```

Fill states:

```text
arc_fill_normal
arc_fill_warning
arc_fill_error
arc_fill_disabled
```

---

### 7.5 Setpoint Increase / Decrease Buttons

Generate plus and minus button assets.

```text
Generate setpoint increase and decrease button assets for a modern LVGL embedded interface.

Target:
- Size: 80x60 px
- Transparent background
- Theme: [dark theme / light theme]
- RGB565-friendly
- Icon-only
- No text labels

Visual requirements:
- Rounded rectangle or soft square.
- Plus symbol for increase.
- Minus symbol for decrease.
- Released state must look raised.
- Pressed state must look depressed or activated.
- Disabled state must look inactive.
- Icon must be clearly visible on RGB565.
```

Output:

```text
dark/btn_plus_released.png
dark/btn_plus_pressed.png
dark/btn_plus_disabled.png
dark/btn_minus_released.png
dark/btn_minus_pressed.png
dark/btn_minus_disabled.png

light/btn_plus_released.png
light/btn_plus_pressed.png
light/btn_plus_disabled.png
light/btn_minus_released.png
light/btn_minus_pressed.png
light/btn_minus_disabled.png
```

---

### 7.6 Start / Stop Action Button

Generate the main process control button.

```text
Generate a large primary action button for a modern LVGL embedded interface.

Target:
- Size: 180x72 px
- Transparent background
- Theme: [dark theme / light theme]
- RGB565-friendly
- No baked text
- Center must remain clean for LVGL dynamic text overlay

Visual requirements:
- Large rounded rectangle.
- Start state should suggest positive action using green or blue tones.
- Stop state should suggest process termination using red or orange tones.
- Pressed state must look visibly depressed.
- Disabled state must be neutral gray and inactive.
- Keep enough flat center area for dynamic text label.
```

Output:

```text
dark/btn_action_start_released.png
dark/btn_action_start_pressed.png
dark/btn_action_stop_released.png
dark/btn_action_stop_pressed.png
dark/btn_action_disabled.png

light/btn_action_start_released.png
light/btn_action_start_pressed.png
light/btn_action_stop_released.png
light/btn_action_stop_pressed.png
light/btn_action_disabled.png
```

---

### 7.7 Menu Button Box

Generate reusable menu button box assets.

```text
Generate a reusable menu button box for settings and info screens.

Target:
- Size: 300x70 px
- Transparent background
- Theme: [dark theme / light theme]
- RGB565-friendly
- No text
- No icons

Visual requirements:
- Rounded rectangular card/button.
- Empty center area for LVGL text overlay.
- Subtle border.
- Subtle shadow.
- Suitable for repeated vertical or grid layout.
- Selected state must be clearly visible.
- Pressed state must look activated.
- Disabled state must look inactive.
```

Output:

```text
dark/menu_box_released.png
dark/menu_box_pressed.png
dark/menu_box_selected.png
dark/menu_box_disabled.png

light/menu_box_released.png
light/menu_box_pressed.png
light/menu_box_selected.png
light/menu_box_disabled.png
```

---

### 7.8 Sidebar Navigation Buttons

Generate sidebar buttons for Main, Settings, and Info.

```text
Generate sidebar navigation button assets for a modern LVGL embedded interface.

Target:
- Size: 96x80 px
- Transparent background
- Theme: [dark theme / light theme]
- RGB565-friendly
- No baked text

Visual requirements:
- Always-visible vertical sidebar button.
- Icon-only or icon with empty label space.
- Main icon: dashboard or home symbol.
- Settings icon: gear symbol.
- Info icon: information symbol.
- Released state must look idle.
- Pressed state must look depressed.
- Selected state must be very clear.
- Disabled state must look inactive.
- Icons must share the same visual style.
```

Output:

```text
dark/sidebar_main_released.png
dark/sidebar_main_pressed.png
dark/sidebar_main_selected.png
dark/sidebar_main_disabled.png

dark/sidebar_settings_released.png
dark/sidebar_settings_pressed.png
dark/sidebar_settings_selected.png
dark/sidebar_settings_disabled.png

dark/sidebar_info_released.png
dark/sidebar_info_pressed.png
dark/sidebar_info_selected.png
dark/sidebar_info_disabled.png

light/sidebar_main_released.png
light/sidebar_main_pressed.png
light/sidebar_main_selected.png
light/sidebar_main_disabled.png

light/sidebar_settings_released.png
light/sidebar_settings_pressed.png
light/sidebar_settings_selected.png
light/sidebar_settings_disabled.png

light/sidebar_info_released.png
light/sidebar_info_pressed.png
light/sidebar_info_selected.png
light/sidebar_info_disabled.png
```

---

## 8. LVGL Integration Requirements

The agent must create a small theme abstraction layer if it does not already exist.

Recommended files:

```text
ui_theme.h
ui_theme.c
ui_assets.h
ui_assets.c
```

If the project already has an equivalent structure, integrate with it instead of duplicating.

---

## 9. Theme Types

Create a theme enum:

```c
typedef enum {
    UI_THEME_DARK = 0,
    UI_THEME_LIGHT
} ui_theme_t;
```

Create an application UI context if needed:

```c
typedef struct {
    ui_theme_t theme;
    bool process_running;
    uint8_t status_state;
    int16_t setpoint_1;
    int16_t setpoint_2;
    int16_t progress_value;
    int16_t arc_value;
} ui_context_t;
```

Do not create global variables if the project already uses a context object. Prefer passing a context pointer through the UI layer.

---

## 10. Asset Accessor API

Create accessors that return the correct LVGL image descriptor according to the active theme.

Example:

```c
const lv_image_dsc_t *ui_asset_bg_main(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_status_green(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_status_yellow(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_status_red(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_status_blue(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_status_gray(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_btn_plus_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_plus_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_plus_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_btn_minus_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_minus_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_minus_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_btn_action_start_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_action_start_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_action_stop_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_action_stop_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_btn_action_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_menu_box_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_menu_box_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_menu_box_selected(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_menu_box_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_sidebar_main_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_main_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_main_selected(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_main_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_sidebar_settings_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_settings_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_settings_selected(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_settings_disabled(ui_theme_t theme);

const lv_image_dsc_t *ui_asset_sidebar_info_released(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_info_pressed(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_info_selected(ui_theme_t theme);
const lv_image_dsc_t *ui_asset_sidebar_info_disabled(ui_theme_t theme);
```

Use `lv_image_dsc_t` for LVGL 9.x. If the project uses an older LVGL version, adapt to `lv_img_dsc_t`.

---

## 11. Theme Style API

Create a theme color/style API for native LVGL widgets.

Recommended declarations:

```c
typedef struct {
    lv_color_t bg;
    lv_color_t panel;
    lv_color_t button;
    lv_color_t button_pressed;
    lv_color_t border;
    lv_color_t accent;
    lv_color_t normal;
    lv_color_t warning;
    lv_color_t error;
    lv_color_t idle;
    lv_color_t disabled;
    lv_color_t text;
    lv_color_t text_muted;
} ui_theme_palette_t;

const ui_theme_palette_t *ui_theme_get_palette(ui_theme_t theme);

void ui_theme_apply_screen(lv_obj_t *screen, ui_theme_t theme);
void ui_theme_apply_label_primary(lv_obj_t *label, ui_theme_t theme);
void ui_theme_apply_label_muted(lv_obj_t *label, ui_theme_t theme);
void ui_theme_apply_bar(lv_obj_t *bar, ui_theme_t theme);
void ui_theme_apply_arc(lv_obj_t *arc, ui_theme_t theme);
```

Implementation requirement:

- Do not apply styles repeatedly in a way that leaks memory.
- Reuse static `lv_style_t` instances where practical.
- Initialize styles once.
- On theme switch, update style colors and invalidate affected objects.

---

## 12. Theme Switching Function

Create or adapt a function like this:

```c
void ui_set_theme(ui_context_t *ctx, ui_theme_t theme)
{
    if (ctx == NULL) {
        return;
    }

    ctx->theme = theme;

    ui_reload_theme_assets(ctx);
    ui_apply_theme_styles(ctx);

    lv_obj_invalidate(lv_scr_act());
}
```

If the UI context does not exist yet, create a minimal one or attach this logic to the current UI state mechanism.

---

## 13. Asset Reload Function

Create a function that updates image sources when theme changes.

Example structure:

```c
void ui_reload_theme_assets(ui_context_t *ctx)
{
    if (ctx == NULL) {
        return;
    }

    ui_theme_t theme = ctx->theme;

    lv_image_set_src(objects.bg_main, ui_asset_bg_main(theme));
    lv_image_set_src(objects.status_marker, ui_asset_status_gray(theme));

    /* Update action button according to process state */
    if (ctx->process_running) {
        lv_image_set_src(objects.btn_action, ui_asset_btn_action_stop_released(theme));
    } else {
        lv_image_set_src(objects.btn_action, ui_asset_btn_action_start_released(theme));
    }

    /* Update sidebar selected states according to active screen */
    ui_update_sidebar_state(ctx);
}
```

Adapt `objects.*` to the actual EEZ Studio / LVGL object names.

---

## 14. Button State Handling

All buttons must visually change between released and pressed.

Preferred implementation options:

### Option A — LVGL Image Button

Use LVGL image button functionality where available.

Pseudo-logic:

```c
lv_imagebutton_set_src(
    btn,
    LV_IMAGEBUTTON_STATE_RELEASED,
    NULL,
    ui_asset_btn_plus_released(theme),
    NULL
);

lv_imagebutton_set_src(
    btn,
    LV_IMAGEBUTTON_STATE_PRESSED,
    NULL,
    ui_asset_btn_plus_pressed(theme),
    NULL
);

lv_imagebutton_set_src(
    btn,
    LV_IMAGEBUTTON_STATE_DISABLED,
    NULL,
    ui_asset_btn_plus_disabled(theme),
    NULL
);
```

If the current LVGL version uses old names, adapt:

```c
lv_imgbtn_set_src(...)
LV_IMGBTN_STATE_RELEASED
LV_IMGBTN_STATE_PRESSED
```

### Option B — Regular LVGL Button + Event Callback

If image button is not suitable, use a normal button and switch image source on events:

```c
static void btn_plus_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *btn = lv_event_get_target(e);
    ui_context_t *ctx = lv_event_get_user_data(e);

    if (ctx == NULL) {
        return;
    }

    if (code == LV_EVENT_PRESSED) {
        lv_image_set_src(btn, ui_asset_btn_plus_pressed(ctx->theme));
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        lv_image_set_src(btn, ui_asset_btn_plus_released(ctx->theme));
    }
}
```

Choose the approach that best matches the existing project.

---

## 15. Start / Stop Button Behavior

The start button must toggle between Start and Stop behavior.

Requirements:

- When not running:
  - Use start button released/pressed assets.
  - Dynamic LVGL label text should display `Start`.
- When running:
  - Use stop button released/pressed assets.
  - Dynamic LVGL label text should display `Stop`.

Do not bake `Start` or `Stop` into the asset.

Pseudo-logic:

```c
void ui_update_action_button(ui_context_t *ctx)
{
    if (ctx == NULL) {
        return;
    }

    if (ctx->process_running) {
        lv_image_set_src(objects.btn_action, ui_asset_btn_action_stop_released(ctx->theme));
        lv_label_set_text(objects.lbl_action, "Stop");
    } else {
        lv_image_set_src(objects.btn_action, ui_asset_btn_action_start_released(ctx->theme));
        lv_label_set_text(objects.lbl_action, "Start");
    }
}
```

If localization is already implemented, replace literal strings with the project translation function.

---

## 16. Sidebar Behavior

The sidebar must always show 3 navigation buttons:

1. Main
2. Settings
3. Info

Requirements:

- Sidebar is visible on all screens.
- Exactly one screen should be selected at a time.
- Selected screen button must use selected asset state.
- Pressed state must be visible during touch press.
- Disabled state may be used if a screen is unavailable.

Suggested enum:

```c
typedef enum {
    UI_SCREEN_MAIN = 0,
    UI_SCREEN_SETTINGS,
    UI_SCREEN_INFO
} ui_screen_id_t;
```

Suggested update function:

```c
void ui_update_sidebar_state(ui_context_t *ctx, ui_screen_id_t active_screen)
{
    if (ctx == NULL) {
        return;
    }

    ui_theme_t theme = ctx->theme;

    lv_image_set_src(
        objects.sidebar_main,
        active_screen == UI_SCREEN_MAIN
            ? ui_asset_sidebar_main_selected(theme)
            : ui_asset_sidebar_main_released(theme)
    );

    lv_image_set_src(
        objects.sidebar_settings,
        active_screen == UI_SCREEN_SETTINGS
            ? ui_asset_sidebar_settings_selected(theme)
            : ui_asset_sidebar_settings_released(theme)
    );

    lv_image_set_src(
        objects.sidebar_info,
        active_screen == UI_SCREEN_INFO
            ? ui_asset_sidebar_info_selected(theme)
            : ui_asset_sidebar_info_released(theme)
    );
}
```

---

## 17. Menu Button Box Usage

The menu button box is a reusable skin.

Usage requirements:

- Use one image asset as the background/skin.
- Add LVGL labels above the image.
- Text must be centered or aligned according to the menu layout.
- Use selected asset for highlighted items.
- Use disabled asset for unavailable items.
- Use pressed asset during touch.

Suggested label approach:

```c
lv_obj_t *box = lv_image_create(parent);
lv_image_set_src(box, ui_asset_menu_box_released(theme));

lv_obj_t *label = lv_label_create(parent);
lv_label_set_text(label, translated_text);
lv_obj_center(label);
```

If using `lv_button`, place image and label inside the button container.

---

## 18. Main Screen Layout Recommendation

Use the 800x480 display approximately as follows:

```text
+---------------------------------------------------------------+
| Sidebar | Main content area                                   |
|  96 px  | 704 px                                               |
|         |                                                       |
| [Main]  | Status marker     Arc gauge       Setpoint 1 +/-      |
| [Set]   | Progress bar      Dynamic values  Setpoint 2 +/-      |
| [Info]  |                                                       |
|         |                Start / Stop button                    |
+---------------------------------------------------------------+
```

Suggested geometry:

```text
Screen:       800x480
Sidebar:      96x480
Content:     704x480

Status marker: 64x64
Progress bar:  300x32
Arc gauge:     180x180 or 220x220
Small buttons: 80x60
Action button: 180x72
Menu box:      300x70
Sidebar btn:   96x80
```

The agent may adjust positions to match the existing project layout.

---

## 19. Recommended Native LVGL Widget Use

Use native LVGL widgets for values and dynamic indicators where practical.

Recommended:

```text
Use image assets for:
- Main background
- Status marker
- Button skins
- Sidebar icons
- Menu boxes

Use native LVGL widgets for:
- Progress value
- Arc value
- Labels
- Numeric setpoints
- Translated text
- Runtime status text
```

Reason:

- Lower memory usage
- Easier theme switching
- Better localization support
- Better runtime performance
- Easier animation/control logic

---

## 20. RGB565 Asset Conversion Requirements

When converting PNG assets for LVGL:

- Use RGB565 for opaque full-screen background assets.
- Use RGB565 with alpha or LVGL-compatible alpha format for transparent components.
- Avoid large full-screen transparent images.
- Prefer opaque full-screen backgrounds.
- Use transparent component images only where needed.
- Keep button images small.
- Avoid high-frequency texture details that increase memory and compression cost.
- Keep gradients simple and visible.

If the project uses LVGL image converter or offline converter, configure output to match the display color format.

---

## 21. File Naming Rules

Use lowercase file names.

Use this pattern:

```text
<component>_<variant>_<state>.png
```

Examples:

```text
btn_action_start_released.png
btn_action_start_pressed.png
sidebar_settings_selected.png
status_red_error.png
progress_fill_warning.png
```

Rules:

- No spaces.
- No uppercase.
- No special characters except underscore.
- Same filenames in `dark/` and `light/`.
- Do not include theme name in the filename if the file is already inside a theme folder.
- Do not rename files randomly after generation.

---

## 22. Code Naming Rules

Use clear C naming.

Recommended prefixes:

```text
ui_theme_*
ui_asset_*
ui_update_*
ui_set_*
ui_get_*
```

Do not use vague names like:

```text
img1
button2
thing
screenstuff
```

---

## 23. Acceptance Criteria

The work is complete only when:

1. A complete asset list exists for both dark and light themes.
2. Every button has at least:
   - Released state
   - Pressed state
3. Menu buttons have:
   - Released state
   - Pressed state
   - Selected state
   - Disabled state
4. Sidebar buttons have:
   - Released state
   - Pressed state
   - Selected state
   - Disabled state
5. Start/Stop button has:
   - Start released
   - Start pressed
   - Stop released
   - Stop pressed
   - Disabled
6. The generated assets contain no baked text.
7. LVGL dynamic labels can be placed over all required buttons.
8. Theme switching changes both:
   - Image assets
   - LVGL style colors
9. Theme switching does not recreate screens unnecessarily.
10. Theme switching does not leak styles or objects.
11. Existing EEZ Studio generated UI code remains intact.
12. The project compiles after integration.
13. The UI remains usable in RGB565.
14. The sidebar remains visible on Main, Settings, and Info screens.
15. The selected sidebar state reflects the current screen.

---

## 24. Recommended Development Steps for the Agent

1. Inspect the project structure.
2. Identify:
   - LVGL version
   - EEZ Studio generated files
   - Existing image asset handling
   - Existing screen object names
   - Existing style/theme files
3. Create or adapt:
   - `ui_theme.h`
   - `ui_theme.c`
   - `ui_assets.h`
   - `ui_assets.c`
4. Create the expected `assets/dark` and `assets/light` folder structure if missing.
5. Add placeholder references for all required assets.
6. Add theme enum and palette definitions.
7. Add theme switching API.
8. Add asset accessor API.
9. Wire main screen background, status marker, action button, menu boxes, and sidebar buttons.
10. Keep progress bar and arc dynamic using native LVGL widgets unless the project requires image-only rendering.
11. Add button event callbacks for pressed/released state if image button states are not already handled.
12. Add a theme toggle control in Settings screen if appropriate.
13. Compile.
14. Fix any LVGL version naming differences.
15. Document remaining manual steps, especially image generation or LVGL image conversion.

---

## 25. Do Not Modify

Unless necessary, do not manually edit generated files from EEZ Studio.

Prefer these approaches:

- Add custom code in user-code regions if available.
- Add separate custom `.c/.h` files.
- Use event callbacks registered after UI initialization.
- Use wrapper functions around generated objects.
- Keep custom theme and asset logic isolated.

If a generated file must be modified, document:

- Which file was modified
- Why it was modified
- How to preserve the change after regeneration

---

## 26. Deliverables

The agent should deliver:

1. Markdown or text report listing all generated/prepared files.
2. Asset folder structure.
3. Theme abstraction source/header files.
4. Asset accessor source/header files.
5. Integration code or patch for existing UI.
6. Notes for converting PNG assets to LVGL-compatible image descriptors.
7. Notes for replacing placeholder assets with final generated images.
8. Compile status.

---

## 27. Final Check Command Suggestions

The agent should run the project’s normal build command.

Examples:

```bash
cmake --build build
```

or, if using STM32CubeIDE generated Makefile:

```bash
make -j
```

or, if using PlatformIO:

```bash
pio run
```

Use the correct command for the actual workspace.

---

## 28. Summary

Implement a theme-ready LVGL demo UI asset system for an 800x480 RGB565 touchscreen. The design must support dark and light themes with identical geometry, complete button states, clean asset naming, reusable menu boxes, an always-visible 3-button sidebar, and a main screen with status, progress, arc, setpoint controls, and a start/stop action button.

The implementation must preserve dynamic LVGL text rendering, localization readiness, and compatibility with an EEZ Studio / LVGL workflow.
