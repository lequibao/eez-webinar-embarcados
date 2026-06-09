/**
  ******************************************************************************
  * @file    svc_temperature_monitor.h
  * @brief   Temperature & heater monitoring service — public interface
  ******************************************************************************
  */
#ifndef SVC_TEMPERATURE_MONITOR_H
#define SVC_TEMPERATURE_MONITOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "cmsis_os2.h"
#include "drv_temperature.h"

/* ---------- Reading struct for service queue ----------------------------- */
typedef struct {
    int32_t    temperature_mdegC[TEMP_CH_COUNT];
    bool       alarm[TEMP_CH_COUNT];
    bool       overtemp[TEMP_CH_COUNT];
    bool       heater_fault[TEMP_CH_COUNT];
    uint8_t    heater_output[TEMP_CH_COUNT];
    bool       plausibility_fault;
    TempStatus status;
    uint32_t   timestamp;
} SvcTemperature_Reading_t;

/* ---------- Public API -------------------------------------------------- */
void                SvcTemperatureMonitor_Start(void);
osMessageQueueId_t  SvcTemperatureMonitor_GetQueue(void);

/* Called from EXTI ISR (CH_2) or polling context (CH_1) */
void SvcTemperatureMonitor_OvertempIsr(TempChannel ch);

#ifdef __cplusplus
}
#endif

#endif /* SVC_TEMPERATURE_MONITOR_H */
