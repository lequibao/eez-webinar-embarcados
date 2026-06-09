/**
  ******************************************************************************
  * @file    drv_time.c
  * @brief   STM32 internal RTC driver — implementation
  ******************************************************************************
  */
#include "drv_time.h"
#include "bsp_time.h"
#include "cmsis_os2.h"
#include "stm32u5xx_hal.h"

/* ---------- Internal state ------------------------------------------------ */
static Time_State_t s_state = { .status = TIME_ERR_NOT_INIT };
static osMutexId_t  s_time_mutex;
static bool         s_initialized = false;

/* ---------- Leap year / days-per-month tables ----------------------------- */
static bool is_leap_year(uint16_t y)
{
    return ((y % 4U == 0U) && (y % 100U != 0U)) || (y % 400U == 0U);
}

static const uint8_t k_days_in_month[12] = {
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

/* ========================================================================= */
/*                       Epoch conversion (pure functions)                    */
/* ========================================================================= */

uint32_t Time_DateTimeToEpoch(const Time_DateTime_t *dt)
{
    if (dt == NULL) { return 0U; }

    uint32_t days = 0U;
    for (uint16_t y = 1970U; y < dt->year; y++)
    {
        days += is_leap_year(y) ? 366U : 365U;
    }
    for (uint8_t m = 1U; m < dt->month; m++)
    {
        days += k_days_in_month[m - 1U];
        if ((m == 2U) && is_leap_year(dt->year)) { days++; }
    }
    days += (uint32_t)(dt->day - 1U);

    return days * 86400UL
         + (uint32_t)dt->hour   * 3600UL
         + (uint32_t)dt->minute * 60UL
         + (uint32_t)dt->second;
}

void Time_EpochToDateTime(uint32_t epoch, Time_DateTime_t *dt)
{
    if (dt == NULL) { return; }

    uint32_t rem = epoch;
    uint32_t days = rem / 86400UL;
    rem %= 86400UL;

    dt->hour   = (uint8_t)(rem / 3600UL);
    rem %= 3600UL;
    dt->minute = (uint8_t)(rem / 60UL);
    dt->second = (uint8_t)(rem % 60UL);

    uint16_t y = 1970U;
    while (true)
    {
        uint32_t ydays = is_leap_year(y) ? 366U : 365U;
        if (days < ydays) { break; }
        days -= ydays;
        y++;
    }
    dt->year = y;

    uint8_t m = 1U;
    while (m <= 12U)
    {
        uint8_t mdays = k_days_in_month[m - 1U];
        if ((m == 2U) && is_leap_year(y)) { mdays++; }
        if (days < mdays) { break; }
        days -= mdays;
        m++;
    }
    dt->month = m;
    dt->day   = (uint8_t)(days + 1U);
}

/* ========================================================================= */
/*                       Elapsed-time pure functions                          */
/* ========================================================================= */

uint32_t Time_DaysElapsed(uint32_t from_epoch, uint32_t now_epoch)
{
    return (now_epoch >= from_epoch) ? (now_epoch - from_epoch) / 86400U : 0U;
}

uint32_t Time_SecondsElapsed(uint32_t from_epoch, uint32_t now_epoch)
{
    return (now_epoch >= from_epoch) ? (now_epoch - from_epoch) : 0U;
}

bool Time_HasDaysElapsed(uint32_t from_epoch, uint32_t now_epoch,
                         uint32_t threshold_days)
{
    return Time_DaysElapsed(from_epoch, now_epoch) >= threshold_days;
}

bool Time_HasSecondsElapsed(uint32_t from_epoch, uint32_t now_epoch,
                            uint32_t threshold_seconds)
{
    return Time_SecondsElapsed(from_epoch, now_epoch) >= threshold_seconds;
}

/* ========================================================================= */
/*                       HAL-backed functions (mutex-protected)               */
/* ========================================================================= */

Time_Status_t Time_Init(void)
{
    if (s_initialized) { return TIME_OK; }

    /* Check RTC clock source ready (LSE or LSI depending on CubeMX config) */
    uint32_t start = HAL_GetTick();
    while (!(RCC->BDCR & RCC_BDCR_LSIRDY) && !(RCC->BDCR & RCC_BDCR_LSERDY))
    {
        if ((HAL_GetTick() - start) > DRV_TIME_LSE_TIMEOUT_MS)
        {
            s_state.status = TIME_ERR_LSE;
            s_state.error_count++;
            return TIME_ERR_LSE;
        }
    }

    /* Create mutex */
    const osMutexAttr_t mutex_attr = { .name = "timeMutex" };
    s_time_mutex = osMutexNew(&mutex_attr);
    if (s_time_mutex == NULL)
    {
        s_state.status = TIME_ERR_HAL;
        s_state.error_count++;
        return TIME_ERR_HAL;
    }

    s_initialized    = true;
    s_state.status   = TIME_OK;
    return TIME_OK;
}

Time_Status_t Time_SetDateTime(const Time_DateTime_t *dt)
{
    if (dt == NULL) { return TIME_ERR_INVALID_ARG; }
    if (!s_initialized) { return TIME_ERR_NOT_INIT; }

    if (osMutexAcquire(s_time_mutex, DRV_TIME_MUTEX_TIMEOUT_MS) != osOK)
    {
        return TIME_ERR_HAL;
    }

    RTC_TimeTypeDef sTime = {0};
    sTime.Hours          = dt->hour;
    sTime.Minutes        = dt->minute;
    sTime.Seconds        = dt->second;
    sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    sTime.StoreOperation = RTC_STOREOPERATION_RESET;

    RTC_DateTypeDef sDate = {0};
    sDate.Year    = (uint8_t)(dt->year - BSP_TIME_YEAR_BASE);
    sDate.Month   = dt->month;
    sDate.Date    = dt->day;
    sDate.WeekDay = RTC_WEEKDAY_MONDAY; /* Not tracked */

    Time_Status_t ret = TIME_OK;
    if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK)
    {
        ret = TIME_ERR_HAL;
        s_state.error_count++;
    }
    else if (HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK)
    {
        ret = TIME_ERR_HAL;
        s_state.error_count++;
    }

    s_state.status = ret;
    osMutexRelease(s_time_mutex);
    return ret;
}

Time_Status_t Time_GetDateTime(Time_DateTime_t *dt)
{
    if (dt == NULL) { return TIME_ERR_INVALID_ARG; }
    if (!s_initialized) { return TIME_ERR_NOT_INIT; }

    if (osMutexAcquire(s_time_mutex, DRV_TIME_MUTEX_TIMEOUT_MS) != osOK)
    {
        return TIME_ERR_HAL;
    }

    RTC_TimeTypeDef sTime;
    RTC_DateTypeDef sDate;

    /* MUST read time before date — STM32 shadow register lock requirement */
    if (HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK)
    {
        s_state.status = TIME_ERR_HAL;
        s_state.error_count++;
        osMutexRelease(s_time_mutex);
        return TIME_ERR_HAL;
    }
    if (HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK)
    {
        s_state.status = TIME_ERR_HAL;
        s_state.error_count++;
        osMutexRelease(s_time_mutex);
        return TIME_ERR_HAL;
    }

    dt->year   = (uint16_t)sDate.Year + BSP_TIME_YEAR_BASE;
    dt->month  = sDate.Month;
    dt->day    = sDate.Date;
    dt->hour   = sTime.Hours;
    dt->minute = sTime.Minutes;
    dt->second = sTime.Seconds;

    s_state.last_epoch       = Time_DateTimeToEpoch(dt);
    s_state.last_update_tick = HAL_GetTick();
    s_state.status           = TIME_OK;

    osMutexRelease(s_time_mutex);
    return TIME_OK;
}

Time_Status_t Time_GetEpoch(uint32_t *epoch_out)
{
    if (epoch_out == NULL) { return TIME_ERR_INVALID_ARG; }

    Time_DateTime_t dt;
    Time_Status_t ret = Time_GetDateTime(&dt);
    if (ret == TIME_OK)
    {
        *epoch_out = Time_DateTimeToEpoch(&dt);
    }
    return ret;
}

/* ========================================================================= */
/*                       Battery voltage                                      */
/* ========================================================================= */

uint32_t Time_GetBatteryVoltage_mV(void)
{
    if (!s_initialized) { return 0U; }

    if (osMutexAcquire(s_time_mutex, DRV_TIME_MUTEX_TIMEOUT_MS) != osOK)
    {
        return 0U;
    }

    uint32_t raw = BSP_Time_ReadVbatADC();
    uint32_t mv  = 0U;

    if (raw > 0U)
    {
        mv = (raw * BSP_TIME_VREF_MV * BSP_TIME_VBAT_DIVIDER) / BSP_TIME_ADC_FULL_SCALE;
        s_state.battery_mv = mv;
    }
    else
    {
        s_state.status = TIME_ERR_ADC;
        s_state.error_count++;
    }

    osMutexRelease(s_time_mutex);
    return mv;
}
