/**
  ******************************************************************************
  * @file    svc_time_monitor.h
  * @brief   Time monitoring service — public interface
  ******************************************************************************
  */
#ifndef SVC_TIME_MONITOR_H
#define SVC_TIME_MONITOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

void     SvcTimeMonitor_Start(void);
uint32_t SVC_Time_GetCachedEpoch(void);
uint32_t SVC_Time_GetBatteryMv(void);

#ifdef __cplusplus
}
#endif

#endif /* SVC_TIME_MONITOR_H */
