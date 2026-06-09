/**
  ******************************************************************************
  * @file    drv_time.h
  * @brief   STM32 internal RTC driver — public API
  ******************************************************************************
  */
#ifndef DRV_TIME_H
#define DRV_TIME_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ---------- Configuration ------------------------------------------------- */
#define DRV_TIME_MUTEX_TIMEOUT_MS    50U     /* Max wait for RTC mutex          */
#define DRV_TIME_LSE_TIMEOUT_MS      3000U   /* LSE ready polling timeout       */

/* ---------- Status codes -------------------------------------------------- */
typedef enum {
    TIME_OK             = 0,
    TIME_ERR_NOT_INIT,       /* Time_Init() has not been called              */
    TIME_ERR_HAL,            /* HAL_RTC_* returned HAL_ERROR or HAL_TIMEOUT  */
    TIME_ERR_LSE,            /* LSE oscillator not ready                     */
    TIME_ERR_INVALID_ARG,    /* NULL pointer or out-of-range date/time       */
    TIME_ERR_ADC,            /* ADC conversion for VBAT failed               */
} Time_Status_t;

/* ---------- Broken-down time struct --------------------------------------- */
typedef struct {
    uint16_t year;      /* Absolute year, e.g. 2025                         */
    uint8_t  month;     /* 1-12                                             */
    uint8_t  day;       /* 1-31                                             */
    uint8_t  hour;      /* 0-23                                             */
    uint8_t  minute;    /* 0-59                                             */
    uint8_t  second;    /* 0-59                                             */
} Time_DateTime_t;

/* ---------- State struct (module-private, read via getters) ---------------- */
typedef struct {
    Time_Status_t status;
    uint32_t      last_epoch;           /* Epoch at last successful read     */
    uint32_t      battery_mv;           /* Last VBAT reading in millivolts   */
    uint32_t      error_count;
    uint32_t      last_update_tick;     /* HAL_GetTick() at last read        */
} Time_State_t;

/* ---------- Public API ---------------------------------------------------- */

/* Lifecycle */
Time_Status_t   Time_Init(void);

/* Calendar access */
Time_Status_t   Time_SetDateTime(const Time_DateTime_t *dt);
Time_Status_t   Time_GetDateTime(Time_DateTime_t *dt);
Time_Status_t   Time_GetEpoch(uint32_t *epoch_out);

/* Pure conversion functions (no hardware access, no mutex) */
uint32_t        Time_DateTimeToEpoch(const Time_DateTime_t *dt);
void            Time_EpochToDateTime(uint32_t epoch, Time_DateTime_t *dt);

/* Pure elapsed-time functions */
uint32_t        Time_DaysElapsed(uint32_t from_epoch, uint32_t now_epoch);
uint32_t        Time_SecondsElapsed(uint32_t from_epoch, uint32_t now_epoch);
bool            Time_HasDaysElapsed(uint32_t from_epoch, uint32_t now_epoch,
                                    uint32_t threshold_days);
bool            Time_HasSecondsElapsed(uint32_t from_epoch, uint32_t now_epoch,
                                       uint32_t threshold_seconds);

/* Battery monitoring */
uint32_t        Time_GetBatteryVoltage_mV(void);

#ifdef __cplusplus
}
#endif

#endif /* DRV_TIME_H */
