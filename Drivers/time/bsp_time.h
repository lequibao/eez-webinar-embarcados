/**
  ******************************************************************************
  * @file    bsp_time.h
  * @brief   Board-support for STM32 internal RTC and VBAT ADC reading
  ******************************************************************************
  */
#ifndef BSP_TIME_H
#define BSP_TIME_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "rtc.h"
#include "adc.h"

/* ---------- Extern HAL handles (declared in CubeMX-generated files) ------- */
extern RTC_HandleTypeDef hrtc;
extern ADC_HandleTypeDef hadc1;

/* ---------- BSP constants ------------------------------------------------- */
#define BSP_TIME_YEAR_BASE           2000U   /* Added to HAL 0-99 BCD year     */
#define BSP_TIME_VREF_MV             3300U   /* ADC reference voltage (mV)     */
#define BSP_TIME_ADC_TIMEOUT_MS      10U     /* PollForConversion timeout      */
#define BSP_TIME_ADC_FULL_SCALE      16383U  /* 14-bit ADC full scale          */
#define BSP_TIME_VBAT_DIVIDER        4U      /* Hardware divider on VBAT ch    */

/* ---------- VBAT monitoring thresholds ------------------------------------ */
#define BSP_TIME_VBAT_CHECK_INTERVAL_MIN  60U    /* Minutes between checks     */
#define BSP_TIME_VBAT_LOW_MV              2400U  /* Low battery threshold (mV) */

/* ---------- BSP API ------------------------------------------------------- */
uint32_t BSP_Time_ReadVbatADC(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_TIME_H */
