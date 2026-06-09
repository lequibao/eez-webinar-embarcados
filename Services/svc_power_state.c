/**
  ******************************************************************************
  * @file    svc_power_state.c
  * @brief   Power button + boot/shutdown overlay for the demo.
  *
  *          State machine OFF → STARTING → ON → SHUTTING_DOWN → OFF.
  *          Plays the boot/shutdown audio clips, drives the on-board RGB
  *          power LED (breathing green when OFF, solid white when ON), and
  *          shows a full-screen overlay while the device is not active.
  *
  *          Business-logic side effects (valves, heaters, comms, etc.) have
  *          been stripped for the demo build.
  ******************************************************************************
  */
#include "svc_power_state.h"

#include <stdbool.h>
#include <stdint.h>

#include "cmsis_os2.h"
#include "main.h"
#include "stm32u5xx_hal.h"

#include "fonts.h"
#include "lvgl/lvgl.h"
#include "screens.h"
#include "settingsmenu.h"
#include "svc_audio.h"
#include "ui.h"
#include "ui_hw_compat.h"

#include "audio/ui_audio.h"
#include "bsp_led.h"

#define SVC_POWER_BUTTON_FLAG         (1UL << 0)

#define SVC_POWER_BUTTON_POLL_MS      50U
#define SVC_POWER_OFF_HOLD_MS         1500U
#define SVC_POWER_START_MIN_MS        900U

#define SVC_POWER_AUDIO_PRIORITY      220U

/* User-port hook: centralize the OFF-state LED policy here so the power
 * indicator can be moved to another board or LED channel without touching
 * the power-state logic below. */
#define USER_POWER_ON_LED_COLOR       RGB_WHITE
#define USER_POWER_OFF_LED_COLOR      RGB_GREEN
#define USER_POWER_LED_INTENSITY_PCT  30U
#define USER_POWER_OFF_LED_RISE_MS    1200U
#define USER_POWER_OFF_LED_FALL_MS    1200U
/* Power-off timing follows the real UI PCM clip so the shutdown audio
 * can be swapped without re-tuning the state machine. */
#define USER_POWER_AUDIO_SAMPLE_RATE_HZ  16000U
#define USER_POWER_OFF_AUDIO_TAIL_MS     250U
#define USER_POWER_PCM_DURATION_MS(samples) \
    ((((samples) * 1000U) + USER_POWER_AUDIO_SAMPLE_RATE_HZ - 1U) / \
     USER_POWER_AUDIO_SAMPLE_RATE_HZ)

static osThreadId_t s_task;
static osEventFlagsId_t s_button_flags;

static volatile SvcPowerState_Mode_t s_mode = SVC_POWER_STATE_OFF;
static volatile uint32_t s_deadline_ms;
static volatile bool s_backlight_pending;

static lv_obj_t *s_overlay;
static lv_obj_t *s_title_label;
static lv_obj_t *s_subtitle_label;
static SvcPowerState_Mode_t s_rendered_mode = (SvcPowerState_Mode_t)(-1);

static const osThreadAttr_t s_task_attr = {
    .name       = "SvcPowerState",
    .priority   = osPriorityAboveNormal,
    .stack_size = 1536U
};

static void UserPowerState_ApplyOffLed(void)
{
    (void)BspRgb_Crossfade(RGB_OFF,
                           USER_POWER_OFF_LED_COLOR,
                           USER_POWER_LED_INTENSITY_PCT,
                           USER_POWER_OFF_LED_RISE_MS,
                           -1,
                           0U);
}

static void UserPowerState_ApplyOnLed(void)
{
    (void)BspRgb_SetColor(USER_POWER_ON_LED_COLOR,
                          USER_POWER_LED_INTENSITY_PCT,
                          150U);
}

static uint32_t power_off_sequence_ms(void)
{
    return USER_POWER_PCM_DURATION_MS(ui_audio_poweroff.sample_count) +
           USER_POWER_OFF_AUDIO_TAIL_MS;
}

static void apply_safe_off_outputs(bool stop_audio)
{
    if (stop_audio) {
        (void)SvcAudio_StopAll();
    }
    s_backlight_pending = false;
    (void)BspLed_SetBacklight(0U, 0U);
    UserPowerState_ApplyOffLed();
}

static void power_on_begin(void)
{
    s_mode = SVC_POWER_STATE_STARTING;
    s_deadline_ms = HAL_GetTick() + SVC_POWER_START_MIN_MS;

    UserPowerState_ApplyOnLed();
    s_backlight_pending = true;
    (void)SvcAudio_PlayFlash(ui_audio_poweron.samples,
                             ui_audio_poweron.sample_count,
                             50U, 0, SVC_POWER_AUDIO_PRIORITY);
}

static void power_off_begin(void)
{
    s_mode = SVC_POWER_STATE_SHUTTING_DOWN;
    s_deadline_ms = HAL_GetTick() + power_off_sequence_ms();

    if (objects.mainscreen != NULL) {
        SettingsMenu_LeaveScreen();
    }

    UserPowerState_ApplyOnLed();
    (void)SvcAudio_PlayFlash(ui_audio_poweroff.samples,
                             ui_audio_poweroff.sample_count,
                             50U, 0, SVC_POWER_AUDIO_PRIORITY);
}

static bool button_is_pressed(void)
{
    return HAL_GPIO_ReadPin(PW_SW_GPIO_Port, PW_SW_Pin) == GPIO_PIN_RESET;
}

static bool button_hold_elapsed(uint32_t hold_ms)
{
    uint32_t elapsed_ms = 0U;

    while (button_is_pressed()) {
        if (elapsed_ms >= hold_ms) {
            return true;
        }
        osDelay(SVC_POWER_BUTTON_POLL_MS);
        elapsed_ms += SVC_POWER_BUTTON_POLL_MS;
    }

    return false;
}

static void task_body(void *argument)
{
    (void)argument;

    for (;;) {
        (void)osEventFlagsWait(s_button_flags, SVC_POWER_BUTTON_FLAG,
                               osFlagsWaitAny, 50U);

        if (s_mode == SVC_POWER_STATE_STARTING) {
            if ((int32_t)(HAL_GetTick() - s_deadline_ms) >= 0) {
                if (objects.mainscreen != NULL) {
                    SettingsMenu_LeaveScreen();
                    loadScreen(SCREEN_ID_MAINSCREEN);
                }
                s_mode = SVC_POWER_STATE_ON;
            }
            continue;
        }

        if (s_mode == SVC_POWER_STATE_SHUTTING_DOWN) {
            if ((int32_t)(HAL_GetTick() - s_deadline_ms) >= 0) {
                apply_safe_off_outputs(true);
                loadScreen(SCREEN_ID_OVERLAYSCREEN);
                s_mode = SVC_POWER_STATE_OFF;
            }
            continue;
        }

        if (s_mode == SVC_POWER_STATE_OFF) {
            if (button_is_pressed()) {
                power_on_begin();
            }
            continue;
        }

        if (button_hold_elapsed(SVC_POWER_OFF_HOLD_MS)) {
            power_off_begin();
        }
    }
}

void SvcPowerState_Start(void)
{
    if (s_task != NULL) {
        return;
    }

    s_button_flags = osEventFlagsNew(NULL);
    s_mode = SVC_POWER_STATE_OFF;
    s_deadline_ms = 0U;
    s_backlight_pending = false;
    s_task = osThreadNew(task_body, NULL, &s_task_attr);
}

void SvcPowerState_PrimeOffState(void)
{
    apply_safe_off_outputs(false);
}

void SvcPowerState_NotifyButtonFromISR(void)
{
    if (s_button_flags == NULL) {
        return;
    }

    (void)osEventFlagsSet(s_button_flags, SVC_POWER_BUTTON_FLAG);
}

bool SvcPowerState_IsInputEnabled(void)
{
    return s_mode == SVC_POWER_STATE_ON;
}

SvcPowerState_Mode_t SvcPowerState_GetMode(void)
{
    return s_mode;
}

static void ensure_overlay(void)
{
    if (s_overlay != NULL) {
        lv_obj_move_foreground(s_overlay);
        return;
    }

    s_overlay = lv_obj_create(lv_layer_sys());
    lv_obj_set_pos(s_overlay, 0, 0);
    lv_obj_set_size(s_overlay, 800, 480);
    lv_obj_set_style_bg_color(s_overlay, lv_color_hex(0x000000),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(s_overlay, LV_OPA_COVER,
                            LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(s_overlay, 0,
                                  LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(s_overlay, 0,
                            LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(s_overlay, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_clear_flag(s_overlay, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_overlay, LV_OBJ_FLAG_CLICKABLE);

    s_title_label = lv_label_create(s_overlay);
    lv_obj_set_style_text_color(s_title_label, lv_color_hex(0xFFFFFF),
                                LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(s_title_label, &ui_font_source_sans_l_100,
                               LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(s_title_label, LV_ALIGN_CENTER, 0, -26);

    s_subtitle_label = lv_label_create(s_overlay);
    lv_obj_set_style_text_color(s_subtitle_label, lv_color_hex(0xC0C0C0),
                                LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(s_subtitle_label, &ui_font_source_sans_sb_30,
                               LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(s_subtitle_label, LV_ALIGN_CENTER, 0, 40);
}

void SvcPowerState_UiTick(void)
{
    ensure_overlay();
    lv_obj_move_foreground(s_overlay);

    if (s_mode == SVC_POWER_STATE_ON) {
        if (!lv_obj_has_flag(s_overlay, LV_OBJ_FLAG_HIDDEN)) {
            lv_obj_add_flag(s_overlay, LV_OBJ_FLAG_HIDDEN);
        }
        s_rendered_mode = s_mode;
        return;
    }

    if (lv_obj_has_flag(s_overlay, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_clear_flag(s_overlay, LV_OBJ_FLAG_HIDDEN);
    }

    if (s_rendered_mode == s_mode) {
        return;
    }

    switch (s_mode) {
    case SVC_POWER_STATE_OFF:
        lv_label_set_text(s_title_label, "Device Off");
        lv_label_set_text(s_subtitle_label, "Press the power button to start");
        break;
    case SVC_POWER_STATE_STARTING:
        lv_label_set_text(s_title_label, "Starting");
        lv_label_set_text(s_subtitle_label, "Loading demo");
        break;
    case SVC_POWER_STATE_SHUTTING_DOWN:
        lv_label_set_text(s_title_label, "FIM");
        lv_label_set_text(s_subtitle_label, "Muito obrigado pela atenção");
        break;
    case SVC_POWER_STATE_ON:
    default:
        break;
    }

    s_rendered_mode = s_mode;
}

void SvcPowerState_OnFramePresented(void)
{
    if (!s_backlight_pending || s_mode == SVC_POWER_STATE_OFF) {
        return;
    }

    (void)BspLed_SetBacklight(SettingsMenu_GetBrightnessPercent(), 0U);
    s_backlight_pending = false;
}
