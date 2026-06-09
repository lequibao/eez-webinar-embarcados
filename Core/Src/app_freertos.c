/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : app_freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os2.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lvgl_port.h"
#include "lvgl/lvgl.h"
#include "ui.h"
#include "dcache.h"
#include "svc_audio.h"
#include "svc_temperature_monitor.h"
#include "svc_time_monitor.h"
#include "svc_led.h"
#include "svc_power_state.h"
#include "languages.h"
#include "settingsmenu.h"
#include "app_context.h"
#include "app_process.h"
#include "app_alarm_log.h"
#include "app_ui_binding.h"
#include "ui_theme.h"
#include "ui_topbar_clock.h"
#include "ui_main_buttons.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
osThreadId_t lvglTaskHandle;
const osThreadAttr_t lvglTask_attributes = {
  .name = "lvglTask",
  .priority = (osPriority_t) osPriorityAboveNormal,
  .stack_size = 26384 * 4
};
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 128 * 4
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void LvglTask(void *argument);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* Hook prototypes */
void vApplicationIdleHook(void);

/* USER CODE BEGIN 2 */
extern uint8_t __ltdc_fb1_start__;
extern uint8_t __ltdc_fb2_start__;

static const uint32_t LVGL_FB_SIZE_BYTES = 800U * 480U * 2U;

static void Lvgl_CleanFramebuffersDCache(void)
{
  (void)HAL_DCACHE_CleanByAddr(&hdcache1, (const uint32_t *)&__ltdc_fb1_start__, LVGL_FB_SIZE_BYTES);
  (void)HAL_DCACHE_CleanByAddr(&hdcache1, (const uint32_t *)&__ltdc_fb2_start__, LVGL_FB_SIZE_BYTES);
}

void vApplicationIdleHook( void )
{
  /* Idle hook — keep empty for the demo. */
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
  (void)xTask;
  (void)pcTaskName;
  taskDISABLE_INTERRUPTS();
  __asm volatile("BKPT #1");
  for(;;);
}

void vApplicationMallocFailedHook(void)
{
  taskDISABLE_INTERRUPTS();
  __asm volatile("BKPT #2");
  for(;;);
}

/* osThreadDetach is declared in cmsis_os2.h but not implemented by the
   FreeRTOS CMSIS-RTOS2 wrapper.  LVGL's lv_cmsis_rtos2.c calls it in
   lv_thread_delete().  FreeRTOS tasks are always "detached" (no join),
   so this is safely a no-op. */
osStatus_t osThreadDetach(osThreadId_t thread_id)
{
  (void)thread_id;
  return osOK;
}
/* USER CODE END 2 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* USER CODE END RTOS_QUEUES */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  lvglTaskHandle = osThreadNew(LvglTask, NULL, &lvglTask_attributes);

  /* Status LEDs, RGB power-LED and display backlight ticker. */
  SvcLed_Start();

  /* I2S audio output (MAX98360 over SAI1) + buzzer (TIM16). */
  SvcAudio_Start();

  /* Power-button FSM: drives boot/shutdown audio + RGB LED + overlay. */
  SvcPowerState_Start();

  /* Analog input demo — polls ADC1/ADC4 and posts readings to a queue. */
  SvcTemperatureMonitor_Start();

  /* RTC clock service. */
  SvcTimeMonitor_Start();

  /* Park the device in OFF: blank backlight, breathing green RGB LED.
   * Touch input and the boot audio are gated until the user presses PW_SW. */
  SvcPowerState_PrimeOffState();
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* USER CODE END RTOS_EVENTS */

}
/* USER CODE BEGIN Header_StartDefaultTask */
/**
* @brief Function implementing the defaultTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN defaultTask */
  (void)argument;
  for(;;)
  {
    osDelay(10);
  }
  /* USER CODE END defaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
void LvglTask(void *argument)
{
  (void)argument;

  Languages_SetLanguage(UI_LANGUAGE_ENGLISH);
  lvgl_port_init();
  ui_init();
  /* ui_init is EEZ-generated and gets clobbered on every regen — keep theme
   * + topbar clock + main-button rebinding here in the user-owned task body. */
  UiTopbarClock_Init();
  UiTheme_Init();
  UiMainButtons_Init();
  SettingsMenu_Init();
  AppContext_Init();
  AppAlarm_Init();
  AppProcess_Init();
  SvcPowerState_UiTick();
  Lvgl_CleanFramebuffersDCache();

  for(;;)
  {
    /* Drain sensor queue, run FSM, drive RGB. Pure state — no widget I/O. */
    AppProcess_Tick();
    ui_tick();
    UiTopbarClock_Tick();
    /* Keep the app-owned values last so the EEZ-generated tick does not
     * immediately repaint stale/blank vars over the live readings. */
    AppUi_PushToWidgets();
    SvcPowerState_UiTick();
    uint32_t sleep_ms = lv_timer_handler();
    Lvgl_CleanFramebuffersDCache();
    SvcPowerState_OnFramePresented();
    if (sleep_ms == 0U) {
      sleep_ms = 1U;
    }
    osDelay(sleep_ms);
  }
}
/* USER CODE END Application */

