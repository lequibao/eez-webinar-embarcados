/**
  ******************************************************************************
  * @file    svc_led.c
  * @brief   FreeRTOS LED service task.
  *
  *          Calls BspLed_Init() once, then BspLed_Tick(HAL_GetTick()) every
  *          SVC_LED_PERIOD_MS milliseconds. Nothing else lives here — see
  *          svc_led.h for the rationale.
  ******************************************************************************
  */
#include "svc_led.h"

#include <stddef.h>

#include "bsp_led.h"
#include "cmsis_os2.h"
#include "FreeRTOS.h"
#include "stm32u5xx_hal.h"

/* ---------- Configuration ------------------------------------------------- */

/* 20 ms tick → smooth pulse/crossfade interpolation, low CPU. */
#define SVC_LED_PERIOD_MS        20U
#define SVC_LED_TASK_STACK_WORDS 256U

static const osThreadAttr_t s_led_task_attr = {
    .name       = "ledTask",
    .priority   = (osPriority_t)osPriorityLow,
    .stack_size = SVC_LED_TASK_STACK_WORDS * 4U,
};

static osThreadId_t s_led_task_handle;

#define SVC_LED_DEFAULT_BRIGHTNESS_PCT 80U

/* ---------- Task body ----------------------------------------------------- */

static void LedServiceTask(void *argument)
{
    (void)argument;

    uint32_t next_wake = osKernelGetTickCount();
    for (;;) {
        BspLed_Tick(HAL_GetTick());
        next_wake += SVC_LED_PERIOD_MS;
        (void)osDelayUntil(next_wake);
    }
}

/* ---------- Public API ---------------------------------------------------- */

void SvcLed_Start(void)
{
    if (s_led_task_handle != NULL) {
        return;
    }

    BspLed_Init();
    (void)BspLed_SetBacklight(SVC_LED_DEFAULT_BRIGHTNESS_PCT, 0U);
    BspLed_Tick(HAL_GetTick());

    s_led_task_handle = osThreadNew(LedServiceTask, NULL, &s_led_task_attr);
}
