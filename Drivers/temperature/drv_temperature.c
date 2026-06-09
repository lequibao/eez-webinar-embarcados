/**
  ******************************************************************************
  * @file    drv_temperature.c
  * @brief   Temperature acquisition & heater control — main update function.
  *
  *          Orchestrates per-channel acquisition (temperature_acq.c) and
  *          heater control (temperature_heater.c), fills the aggregated result.
  ******************************************************************************
  */
#include "drv_temperature.h"

/* Linear input defaults: map 0..3.3V (12-bit) to 0..60C. */
#define TEMP_LINEAR_FULL_SCALE_MDEGC   60000
#define TEMP_LINEAR_GAIN_MILLIUNITS    ((TEMP_LINEAR_FULL_SCALE_MDEGC * 1000 + 2047) / 4095)

/* ---------- Internal prototypes (defined in sibling .c files) ----------- */
extern bool temperature_acq_process(TempChannelState* st,
                                    const TempChannelConfig* cfg,
                                    uint16_t raw_adc);

extern void temperature_acq_alarm(TempChannelState* st);

extern void temperature_heater_process(TempChannelState* st,
                                       const TempConfig* config,
                                       uint32_t timestamp_ms,
                                       TempChannel ch);

extern bool temperature_plausibility_ok(const TempChannelState* state_ch1,
                                        const TempChannelState* state_ch2,
                                        const TempConfig*       config,
                                        bool*                   fault);

extern TempStatus temperature_reset(TempChannelState* state);

/* ---------- Channel ROM configs ----------------------------------------- */
static const TempChannelConfig k_ch1_config = {
    .adc_channel_index   = 0,       /* TEMP_1: ADC4 channel 7 (PG0) */
    .adc_resolution_bits = 12,      /* ADC4 is 12-bit */
    .vref_mv             = 3300,
    .cal_gain_milliunits = TEMP_LINEAR_GAIN_MILLIUNITS,
    .cal_offset_mdegC    = 0,
    /* Circuit produces ~4 LSB @ 20°C and ~4055 LSB @ 60°C on 12 bits.       *
     * Only reject hard-railed readings (shorted / disconnected sensor).     */
    .adc_min_raw         = 2,
    .adc_max_raw         = 4093,
    .avg_window          = 4,
    .sample_period_ms    = 100,
};

static const TempChannelConfig k_ch2_config = {
    .adc_channel_index   = 1,       /* TEMP_2: mirrored from TEMP_1 */
    .adc_resolution_bits = 12,      /* mirrored 12-bit input */
    .vref_mv             = 3300,
    .cal_gain_milliunits = TEMP_LINEAR_GAIN_MILLIUNITS,
    .cal_offset_mdegC    = 0,
    /* Mirror CH1: reject hard-railed readings. */
    .adc_min_raw         = 2,
    .adc_max_raw         = 4093,
    .avg_window          = 4,
    .sample_period_ms    = 100,
};

static const TempConfig k_config = {
    .default_unit             = TEMP_UNIT_CELSIUS,
    .plausibility_delta_mdegC = 5000,
    .heater_fault_window_ms   = 30000,
    .heater_min_rise_mdegC    = 500,
    .channels                 = { &k_ch1_config, &k_ch2_config },
};

/* ---------- Module-private state ---------------------------------------- */
static TempChannelState s_state[TEMP_CH_COUNT];

/* ========================================================================= */
/*                       Public API                                          */
/* ========================================================================= */

void Temperature_Init(void)
{
    temperature_reset(&s_state[TEMP_CH_1]);
    temperature_reset(&s_state[TEMP_CH_2]);
}

TempStatus Temperature_Update(const uint16_t* adc_buffer,
                              uint32_t        timestamp_ms,
                              TempResult*     result)
{
    if (!adc_buffer || !result) {
        return TEMP_ERR_INVALID_ARG;
    }

    /* Zero-init the result */
    TempResult zero = {0};
    *result = zero;

    TempStatus worst = TEMP_OK;

    for (int ch = 0; ch < TEMP_CH_COUNT; ch++) {
        TempChannelState*        st  = &s_state[ch];
        const TempChannelConfig* cfg = k_config.channels[ch];

        /* Rate-limit: skip if not enough time has elapsed */
        uint32_t elapsed = timestamp_ms - st->last_sample_ms;
        if (elapsed < cfg->sample_period_ms) {
            result->temperature_mdegC[ch] = st->temperature_mdegC;
            result->reading_valid[ch]     = st->reading_valid;
            result->alarm[ch]             = st->alarm_active;
            result->overtemp[ch]          = st->overtemp_flag;
            result->heater_fault[ch]      = st->heater_fault;
            result->heater_output[ch]     = st->heater_output;
            continue;
        }

        st->last_sample_ms = timestamp_ms;

        /* 1. Acquisition pipeline */
        uint16_t raw_adc = adc_buffer[cfg->adc_channel_index];
        bool valid = temperature_acq_process(st, cfg, raw_adc);

        if (!valid && worst == TEMP_OK) {
            worst = TEMP_ERR_INVALID_READING;
        }

        /* 2. Alarm evaluation */
        temperature_acq_alarm(st);

        /* 3. Heater control */
        temperature_heater_process(st, &k_config, timestamp_ms, (TempChannel)ch);

        /* 4. Fill per-channel result */
        result->temperature_mdegC[ch] = st->temperature_mdegC;
        result->reading_valid[ch]     = st->reading_valid;
        result->alarm[ch]             = st->alarm_active;
        result->overtemp[ch]          = st->overtemp_flag;
        result->heater_fault[ch]      = st->heater_fault;
        result->heater_output[ch]     = st->heater_output;

        /* Display conversion */
        float temp_c = (float)st->temperature_mdegC / 1000.0f;
        if (k_config.default_unit == TEMP_UNIT_FAHRENHEIT) {
            result->temperature_display[ch] = temp_c * 9.0f / 5.0f + 32.0f;
        } else {
            result->temperature_display[ch] = temp_c;
        }

        /* Track worst status */
        if (st->overtemp_flag && worst != TEMP_ERR_INVALID_CONFIG) {
            worst = TEMP_ERR_OVERTEMP;
        }
        if (st->heater_fault && worst == TEMP_OK) {
            worst = TEMP_ERR_HEATER_FAULT;
        }
    }

    /* 5. Plausibility check */
    bool plaus_fault = false;
    temperature_plausibility_ok(&s_state[0], &s_state[1], &k_config,
                                &plaus_fault);
    result->plausibility_fault = plaus_fault;
    if (plaus_fault && worst == TEMP_OK) {
        worst = TEMP_ERR_PLAUSIBILITY;
    }

    result->status = worst;
    return worst;
}

/* ---------- ISR interface ----------------------------------------------- */

void Temperature_OvertempIsr(TempChannel ch)
{
    if (ch < TEMP_CH_COUNT) {
        s_state[ch].overtemp_flag = true;
    }
}
