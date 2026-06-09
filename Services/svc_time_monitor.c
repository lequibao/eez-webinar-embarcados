/**
  ******************************************************************************
  * @file    svc_time_monitor.c
  * @brief   FreeRTOS service task — RTC epoch caching & VBAT monitoring
  *
  *          Calls Time_Init(), refreshes cached epoch once per minute,
  *          checks backup battery voltage at a configurable interval.
  ******************************************************************************
  */
#include "drv_time.h"
#include "bsp_time.h"
#include "cmsis_os2.h"
#include "FreeRTOS.h"
#include "stm32u5xx_hal.h"

#define RTC_BKUP_MAGIC  0x32F2U

/* ---------- Configuration ------------------------------------------------- */
#define TIME_MON_STACK_WORDS     256U
#define TIME_MON_LOOP_PERIOD_MS  1000U   /* 1 second */

/* ---------- Fault codes (placeholder until alarm subsystem exists) --------- */
#define FAULT_TIME_BATTERY_LOW   0x0100U
#define FAULT_TIME_LSE_FAIL      0x0101U

/* ---------- Task handle --------------------------------------------------- */
static osThreadId_t   s_time_task_handle;
static osMutexId_t    s_cache_mutex;

static const osThreadAttr_t s_time_task_attr = {
    .name       = "timeMonTask",
    .priority   = (osPriority_t)osPriorityLow,
    .stack_size = TIME_MON_STACK_WORDS * 4
};

/* ---------- Cached values ------------------------------------------------- */
static volatile uint32_t g_time_epoch   = 0U;
static volatile uint32_t g_time_bat_mv  = 0U;

/* ---------- Forward declaration ------------------------------------------- */
static void TimeMonitorTask(void *argument);

/* ========================================================================= */
/*                       Public API                                          */
/* ========================================================================= */

uint32_t SVC_Time_GetCachedEpoch(void)
{
    uint32_t val = 0U;
    if (osMutexAcquire(s_cache_mutex, 10U) == osOK)
    {
        val = g_time_epoch;
        osMutexRelease(s_cache_mutex);
    }
    return val;
}

uint32_t SVC_Time_GetBatteryMv(void)
{
    uint32_t val = 0U;
    if (osMutexAcquire(s_cache_mutex, 10U) == osOK)
    {
        val = g_time_bat_mv;
        osMutexRelease(s_cache_mutex);
    }
    return val;
}

void SvcTimeMonitor_Start(void)
{
    const osMutexAttr_t mutex_attr = { .name = "timeCacheMtx" };
    s_cache_mutex      = osMutexNew(&mutex_attr);
    s_time_task_handle = osThreadNew(TimeMonitorTask, NULL, &s_time_task_attr);
}

/* ========================================================================= */
/*                       Task body                                           */
/* ========================================================================= */

static void TimeMonitorTask(void *argument)
{
    (void)argument;

    Time_Status_t init_status = Time_Init();
    if (init_status == TIME_ERR_LSE)
    {
        /* LSE/LSI not running — RTC cannot be trusted. Post fault and suspend. */
        /* TODO: post FAULT_TIME_LSE_FAIL to alarm queue when available */
        (void)FAULT_TIME_LSE_FAIL;
        osThreadSuspend(osThreadGetId());
    }

    /* Only set a default time on very first boot (backup register not yet written) */
    if (HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR1) != RTC_BKUP_MAGIC)
    {
        const Time_DateTime_t initial_dt = {
            .year   = 2026U,
            .month  = 4U,
            .day    = 9U,
            .hour   = 12U,
            .minute = 0U,
            .second = 0U,
        };
        Time_SetDateTime(&initial_dt);
        HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1, RTC_BKUP_MAGIC);
    }

    const uint32_t vbat_check_threshold = BSP_TIME_VBAT_CHECK_INTERVAL_MIN * 60U;
    uint32_t vbat_check_counter = vbat_check_threshold; /* trigger on first loop */

    for (;;)
    {
        /* Refresh cached epoch */
        uint32_t epoch = 0U;
        if (Time_GetEpoch(&epoch) == TIME_OK)
        {
            if (osMutexAcquire(s_cache_mutex, 10U) == osOK)
            {
                g_time_epoch = epoch;
                osMutexRelease(s_cache_mutex);
            }
        }

        /* Periodic VBAT check */
        vbat_check_counter++;
        if (vbat_check_counter >= vbat_check_threshold)
        {
            vbat_check_counter = 0U;
            uint32_t mv = Time_GetBatteryVoltage_mV();
            if (osMutexAcquire(s_cache_mutex, 10U) == osOK)
            {
                g_time_bat_mv = mv;
                osMutexRelease(s_cache_mutex);
            }
            if ((mv > 0U) && (mv < BSP_TIME_VBAT_LOW_MV))
            {
                /* TODO: post FAULT_TIME_BATTERY_LOW to alarm queue */
                (void)FAULT_TIME_BATTERY_LOW;
            }
        }

        osDelay(TIME_MON_LOOP_PERIOD_MS);
    }
}
