#include "screens.h"
#include "ui.h"
#include "images.h"
#include "actions.h"
#include "vars.h"

#include <stdbool.h>
#include <string.h>

static int16_t s_currentScreen = -1;

static lv_obj_t *get_lvgl_obj_from_index(int32_t index) {
    if (index < 0) {
        return NULL;
    }
    return ((lv_obj_t **)&objects)[index];
}

static void load_screen_impl(enum ScreensEnum screenId, bool animated) {
    s_currentScreen = (int16_t)screenId - 1;
    lv_obj_t *screen = get_lvgl_obj_from_index(s_currentScreen);
    if (screen == NULL) {
        s_currentScreen = -1;
        return;
    }
    if (objects.leftsidebar != NULL) {
        lv_obj_set_parent(objects.leftsidebar, lv_layer_top());
    }
    if (animated) {
        lv_scr_load_anim(screen, LV_SCR_LOAD_ANIM_FADE_IN, 200, 0, false);
    } else {
        lv_scr_load(screen);
    }
}

void loadScreen(enum ScreensEnum screenId)          { load_screen_impl(screenId, true);  }
void loadScreenImmediate(enum ScreensEnum screenId) { load_screen_impl(screenId, false); }

void showOverlayHostScreen(void) {
    s_currentScreen = -1;
    if (objects.overlayscreen != NULL) {
        lv_scr_load(objects.overlayscreen);
    }
}

#ifdef EEZ_LVGL_SIMULATOR
/* Simulator-only app-layer wiring. On hardware these run on LvglTask in
 * Core/Src/app_freertos.c, which the EEZ Studio simulator does not compile —
 * without them the theme switch and the home-screen setpoint buttons do
 * nothing in the simulator. Guarded so firmware builds are unaffected. */
#include "app_context.h"
#include "app_process.h"
#include "app_alarm_log.h"
#include "app_ui_binding.h"
#include "ui_main_buttons.h"
#include "ui_theme.h"
#include "ui_topbar_clock.h"
#include "settingsmenu.h"
#endif

void ui_init() {
    create_screens();
    showOverlayHostScreen();
        loadScreen(SCREEN_ID_MAINSCREEN);

#ifdef EEZ_LVGL_SIMULATOR
    /* Mirror the firmware LvglTask bring-up so the simulator behaves like the
     * device: theme controller, main-button rebinding, and the app state. */
    UiTopbarClock_Init();
    UiTheme_Init();
    UiMainButtons_Init();
    SettingsMenu_Init();
    AppContext_Init();
    AppAlarm_Init();
    AppProcess_Init();

    /* Start the home-screen numbers at zero so the setpoint buttons step the
     * value up and down from 0. */
    AppContext_SetTemperatureSetpoint_x10(0);
    AppContext_SetTemperatureValue_x10(0);
#endif
}

void ui_tick() {
#ifdef EEZ_LVGL_SIMULATOR
    AppProcess_Tick();
#endif
    tick_screen(s_currentScreen);
#ifdef EEZ_LVGL_SIMULATOR
    UiTopbarClock_Tick();
    AppUi_PushToWidgets();
#endif
}