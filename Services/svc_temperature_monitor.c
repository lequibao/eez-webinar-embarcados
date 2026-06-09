/**
  ******************************************************************************
  * @file    svc_temperature_monitor.c
  * @brief   FreeRTOS service task — analog input demo via PT1000 channels
  *
    *          Polls ADC4 (TEMP_1) every TEMP_MON_POLL_PERIOD_MS, mirrors it
    *          into TEMP_2, runs the temperature driver update, and posts results
    *          to a queue consumed by the UI layer for display.
  *
  *          Heater control, alarms, and safety integration have been stripped
  *          for the demo build.
  ******************************************************************************
  */
#include "svc_temperature_monitor.h"

#include <stddef.h>
#include <stdint.h>

#include "main.h"
#include "adc.h"
#include "cmsis_os2.h"
#include "FreeRTOS.h"
#include "queue.h"

/* ---------- Configuration ------------------------------------------------ */
#define TEMP_MON_STACK_WORDS    256U
#define TEMP_MON_POLL_PERIOD_MS 100U
#define TEMP_MON_QUEUE_DEPTH    4U

/* ---------- ADC sample buffer (defined in main.c) ------------------------ */
extern uint16_t adc_dma_buffer[2];

/* ---------- Task & queue handles ---------------------------------------- */
static osThreadId_t       s_temp_task_handle;
static osMessageQueueId_t s_temp_queue_handle;

static const osThreadAttr_t s_temp_task_attr = {
    .name       = "tempMonTask",
    .priority   = (osPriority_t)osPriorityNormal,
    .stack_size = TEMP_MON_STACK_WORDS * 4,
};

static void TemperatureMonitorTask(void* argument);

/* ========================================================================= */
/*                       Public API                                          */
/* ========================================================================= */

osMessageQueueId_t SvcTemperatureMonitor_GetQueue(void)
{
    return s_temp_queue_handle;
}

void SvcTemperatureMonitor_Start(void)
{
    s_temp_queue_handle = osMessageQueueNew(TEMP_MON_QUEUE_DEPTH,
                                            sizeof(SvcTemperature_Reading_t),
                                            NULL);
    s_temp_task_handle  = osThreadNew(TemperatureMonitorTask, NULL,
                                      &s_temp_task_attr);
}

void SvcTemperatureMonitor_OvertempIsr(TempChannel ch)
{
    Temperature_OvertempIsr(ch);
}

/* ========================================================================= */
/*                       Task body                                           */
/* ========================================================================= */

static void TemperatureMonitorTask(void* argument)
{
    (void)argument;

    Temperature_Init();

    /* STM32U5 requires calibration before first conversion. */
    (void)HAL_ADCEx_Calibration_Start(&hadc4, ADC_CALIB_OFFSET,
                                     ADC_SINGLE_ENDED);

    for (;;)
    {
        TempResult result;
        osDelay(TEMP_MON_POLL_PERIOD_MS);

        HAL_ADC_Start(&hadc4);
        if (HAL_ADC_PollForConversion(&hadc4, 10) == HAL_OK) {
            adc_dma_buffer[0] = (uint16_t)HAL_ADC_GetValue(&hadc4);
        }
        HAL_ADC_Stop(&hadc4);

        /* TEMP_2 mirror: same 12-bit sample as TEMP_1. */
        adc_dma_buffer[1] = adc_dma_buffer[0];

        Temperature_Update(adc_dma_buffer, HAL_GetTick(), &result);

        SvcTemperature_Reading_t reading = {
            .temperature_mdegC = { result.temperature_mdegC[0],
                                   result.temperature_mdegC[1] },
            .alarm             = { result.alarm[0], result.alarm[1] },
            .overtemp          = { result.overtemp[0], result.overtemp[1] },
            .heater_fault      = { result.heater_fault[0],
                                   result.heater_fault[1] },
            .heater_output     = { result.heater_output[0],
                                   result.heater_output[1] },
            .plausibility_fault = result.plausibility_fault,
            .status            = result.status,
            .timestamp         = HAL_GetTick(),
        };

        if (osMessageQueueGetSpace(s_temp_queue_handle) == 0) {
            SvcTemperature_Reading_t discard;
            osMessageQueueGet(s_temp_queue_handle, &discard, NULL, 0);
        }
        osMessageQueuePut(s_temp_queue_handle, &reading, 0, 0);
    }
}
