#ifndef SVC_POWER_STATE_H
#define SVC_POWER_STATE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    SVC_POWER_STATE_OFF = 0,
    SVC_POWER_STATE_STARTING,
    SVC_POWER_STATE_ON,
    SVC_POWER_STATE_SHUTTING_DOWN
} SvcPowerState_Mode_t;

void SvcPowerState_Start(void);
void SvcPowerState_PrimeOffState(void);
void SvcPowerState_NotifyButtonFromISR(void);
void SvcPowerState_UiTick(void);
void SvcPowerState_OnFramePresented(void);

bool SvcPowerState_IsInputEnabled(void);
SvcPowerState_Mode_t SvcPowerState_GetMode(void);

#ifdef __cplusplus
}
#endif

#endif /* SVC_POWER_STATE_H */
