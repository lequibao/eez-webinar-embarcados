/**
  ******************************************************************************
  * @file    drv_temperature.h
  * @brief   Temperature acquisition & heater control — public API
  *
  *          Two channels: TEMP_1 (ADC4, PG0) and TEMP_2 (ADC1, PB2).
  *          Driver owns its own state — callers use getters/setters.
  ******************************************************************************
  */
#ifndef DRV_TEMPERATURE_H
#define DRV_TEMPERATURE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ---------- Channel identifiers ----------------------------------------- */
typedef enum {
    TEMP_CH_1 = 0,
    TEMP_CH_2 = 1,
    TEMP_CH_COUNT
} TempChannel;

/* ---------- Temperature unit selection ---------------------------------- */
typedef enum {
    TEMP_UNIT_CELSIUS    = 0,
    TEMP_UNIT_FAHRENHEIT = 1,
} TempUnit;

/* ---------- Status / error codes ---------------------------------------- */
typedef enum {
    TEMP_OK                  =  0,
    TEMP_ERR_INVALID_ARG     = -1,
    TEMP_ERR_INVALID_CONFIG  = -2,
    TEMP_ERR_INVALID_READING = -3,
    TEMP_ERR_OVERTEMP        = -4,
    TEMP_ERR_HEATER_FAULT    = -5,
    TEMP_ERR_PLAUSIBILITY    = -6,
} TempStatus;

/* ---------- Per-channel compile-time configuration (ROM) ---------------- */
typedef struct {
    uint8_t  adc_channel_index;
    uint16_t adc_resolution_bits;
    uint16_t vref_mv;
    int32_t  cal_gain_milliunits;   /* 1000 = 1.0 */
    int32_t  cal_offset_mdegC;

    /* Sensor transfer is a PT1000 + difference-amplifier network — inversion
     * is implemented in temperature_acq.c. Board-specific circuit constants
     * (Rv, Gain) live next to the math. No per-channel linear params here.  */

    uint16_t adc_min_raw;
    uint16_t adc_max_raw;
    uint8_t  avg_window;            /* 1..8; 1 = no averaging */
    uint32_t sample_period_ms;
} TempChannelConfig;

/* ---------- Module-level compile-time configuration --------------------- */
typedef struct {
    TempUnit                 default_unit;
    int32_t                  plausibility_delta_mdegC; /* 0 = disabled */
    uint32_t                 heater_fault_window_ms;
    int32_t                  heater_min_rise_mdegC;
    const TempChannelConfig* channels[TEMP_CH_COUNT];
} TempConfig;

/* ---------- Runtime state — one per channel, driver-owned --------------- */
typedef struct {
    /* Acquisition */
    uint16_t  avg_buffer[8];
    uint8_t   avg_index;
    uint8_t   avg_count;
    uint16_t  last_raw_adc;
    int32_t   voltage_mv;
    int32_t   temperature_mdegC;
    bool      reading_valid;

    /* Alarm */
    int32_t   alarm_threshold_mdegC;
    int32_t   alarm_hyst_mdegC;
    bool      alarm_active;

    /* Runtime offset (additive on top of factory cal_offset_mdegC) */
    int32_t   runtime_offset_mdegC;

    /* Overtemperature (set from ISR or polling shim) */
    volatile bool overtemp_flag;

    /* Heater control */
    int32_t   setpoint_mdegC;
    bool      heater_enabled;
    uint8_t   heater_output;        /* 0 or 1 (digital on/off) */
    bool      heater_fault;
    uint32_t  heater_on_since_ms;
    int32_t   temp_at_heater_on_mdegC;


    /* Timing */
    uint32_t  last_sample_ms;
} TempChannelState;

/* ---------- Aggregated output per update cycle -------------------------- */
typedef struct {
    int32_t    temperature_mdegC[TEMP_CH_COUNT];
    float      temperature_display[TEMP_CH_COUNT];
    bool       reading_valid[TEMP_CH_COUNT];
    bool       alarm[TEMP_CH_COUNT];
    bool       overtemp[TEMP_CH_COUNT];
    bool       heater_fault[TEMP_CH_COUNT];
    bool       plausibility_fault;
    uint8_t    heater_output[TEMP_CH_COUNT];
    TempStatus status;
} TempResult;

/* ---------- Public API -------------------------------------------------- */
void       Temperature_Init(void);
TempStatus Temperature_Update(const uint16_t* adc_buffer, uint32_t timestamp_ms,
                              TempResult* result);

/* ---------- ISR interface ----------------------------------------------- */
void       Temperature_OvertempIsr(TempChannel ch);

#ifdef __cplusplus
}
#endif

#endif /* DRV_TEMPERATURE_H */
