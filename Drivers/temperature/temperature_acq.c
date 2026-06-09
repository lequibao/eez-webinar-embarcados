/**
  ******************************************************************************
  * @file    temperature_acq.c
  * @brief   Temperature acquisition pipeline — ADC → PT1000 resistance → °C.
  *
  *          Board circuit (identical on TEMP_1 and TEMP_2):
  *
  *                      VDDA
  *                       │
  *                       ├─── Rv ───┬──────── URt ─────► diff-amp (+)
  *                       │          │                       │
  *                     (Rv =       [PT1000]              Uadu = (URt − VDDA/2)
  *                   1k2 ∥ 30k)      │                          × Gain + VDDA/2
  *                       │          GND                        │
  *                       │                                     ▼
  *                       └───────────────────────────────────► ADC
  *
  *          Gain = Rg/Re + 1 = 4300/150 + 1
  *          Inversion:  Uadu → URt → Rt → t  (IEC 751 positive branch)
  ******************************************************************************
  */
#include <math.h>
#include "drv_temperature.h"

/* Linear input mode: map ADC counts to temperature via per-channel gain/offset. */
#define TEMP_ACQ_LINEAR_INPUT 1

/* ---------- PT1000 coefficients (DIN IEC 751, positive-T branch) --------- */
#define PT1000_R0_OHM        1000.0f
#define PT1000_A             3.9083e-3f
#define PT1000_B            (-5.775e-7f)

/* ---------- Signal-conditioning network --------------------------------- */
#define CIRCUIT_RV_OHM       1153.846f      /* 1k2 || 30k                    */
#define CIRCUIT_GAIN        (4300.0f / 150.0f + 1.0f)   /* = 29.6667         */

/* ---------- Reasonable post-conversion temperature clamp ---------------- */
#define TEMP_MIN_VALID_MDEGC (-50000)
#define TEMP_MAX_VALID_MDEGC (200000)

/* ---------- Internal helpers -------------------------------------------- */

static uint16_t avg_push(TempChannelState* st, const TempChannelConfig* cfg,
                         uint16_t raw)
{
    st->avg_buffer[st->avg_index] = raw;
    st->avg_index = (uint8_t)((st->avg_index + 1u) % cfg->avg_window);
    if (st->avg_count < cfg->avg_window) {
        st->avg_count++;
    }

    uint32_t sum = 0;
    for (uint8_t i = 0; i < st->avg_count; i++) {
        sum += st->avg_buffer[i];
    }
    return (uint16_t)(sum / st->avg_count);
}

/* ---------- Acquisition pipeline for one channel ------------------------ */

bool temperature_acq_process(TempChannelState* st,
                             const TempChannelConfig* cfg,
                             uint16_t raw_adc)
{
    st->last_raw_adc = raw_adc;

    /* Range check — detect hard-railed ADC (shorted/open sensor) */
    if (raw_adc < cfg->adc_min_raw || raw_adc > cfg->adc_max_raw) {
        st->reading_valid = false;
        return false;
    }

    /* Rolling average */
    uint16_t averaged = avg_push(st, cfg, raw_adc);

    /* ADC count → voltage at amplifier output (Uadu, in volts) */
    uint32_t adc_max_val = ((uint32_t)1u << cfg->adc_resolution_bits) - 1u;
    float    vref_v      = (float)cfg->vref_mv * 0.001f;
    float    offset_v    = vref_v * 0.5f;
    float    uadu        = (float)averaged * vref_v / (float)adc_max_val;

    /* Store ADC-input voltage (mV) for diagnostics */
    st->voltage_mv = (int32_t)(uadu * 1000.0f + 0.5f);

#if TEMP_ACQ_LINEAR_INPUT
    int32_t temp_mdegC = (int32_t)(((int64_t)averaged *
                                   cfg->cal_gain_milliunits) / 1000);
    temp_mdegC += cfg->cal_offset_mdegC + st->runtime_offset_mdegC;

    if (temp_mdegC < TEMP_MIN_VALID_MDEGC || temp_mdegC > TEMP_MAX_VALID_MDEGC) {
        st->reading_valid = false;
        return false;
    }

    st->temperature_mdegC = temp_mdegC;
    st->reading_valid = true;
    return true;
#else

    /* Undo amplifier gain to recover voltage across the PT1000 */
    float urt = (uadu - offset_v) / CIRCUIT_GAIN + offset_v;

    /* URt = VDDA · Rt / (Rv + Rt)  →  Rt = URt · Rv / (VDDA − URt) */
    float vdiff = vref_v - urt;
    if (vdiff <= 1e-6f || urt <= 0.0f) {
        st->reading_valid = false;
        return false;
    }
    float rt = urt * CIRCUIT_RV_OHM / vdiff;

    /* R(T) = R0·(1 + A·T + B·T²)  →  quadratic in T (positive-T branch).    */
    float ratio = rt / PT1000_R0_OHM;
    float disc  = PT1000_A * PT1000_A - 4.0f * PT1000_B * (1.0f - ratio);
    if (disc < 0.0f) {
        st->reading_valid = false;
        return false;
    }
    float temp_c = (-PT1000_A + sqrtf(disc)) / (2.0f * PT1000_B);

    /* °C → m°C (round, not truncate, to avoid 1-lsb bias) */
    int32_t temp_mdegC = (temp_c >= 0.0f)
                       ? (int32_t)(temp_c * 1000.0f + 0.5f)
                       : (int32_t)(temp_c * 1000.0f - 0.5f);

    if (temp_mdegC < TEMP_MIN_VALID_MDEGC || temp_mdegC > TEMP_MAX_VALID_MDEGC) {
        st->reading_valid = false;
        return false;
    }

    /* Apply calibration (gain x1000, additive mdegC) */
    int32_t temp_cal = (int32_t)(((int64_t)temp_mdegC *
                                  cfg->cal_gain_milliunits) / 1000);
    temp_cal += cfg->cal_offset_mdegC;
    temp_cal += st->runtime_offset_mdegC;

    st->temperature_mdegC = temp_cal;
    st->reading_valid = true;
    return true;
#endif
}

/* ---------- Alarm logic ------------------------------------------------- */

void temperature_acq_alarm(TempChannelState* st)
{
    if (!st->reading_valid) {
        return; /* Preserve previous alarm state */
    }

    if (st->temperature_mdegC >= st->alarm_threshold_mdegC) {
        st->alarm_active = true;
    } else if (st->temperature_mdegC <
               st->alarm_threshold_mdegC - st->alarm_hyst_mdegC) {
        st->alarm_active = false;
    }
}

/* ---------- Plausibility check ------------------------------------------ */

bool temperature_plausibility_ok(const TempChannelState* state_ch1,
                                 const TempChannelState* state_ch2,
                                 const TempConfig*       config,
                                 bool*                   fault)
{
    if (config->plausibility_delta_mdegC == 0) {
        if (fault) { *fault = false; }
        return true;
    }

    if (!state_ch1->reading_valid || !state_ch2->reading_valid) {
        if (fault) { *fault = true; }
        return false;
    }

    int32_t delta = state_ch1->temperature_mdegC - state_ch2->temperature_mdegC;
    if (delta < 0) { delta = -delta; }

    bool ok = (delta <= config->plausibility_delta_mdegC);
    if (fault) { *fault = !ok; }
    return ok;
}

/* ---------- Query ------------------------------------------------------- */

TempStatus temperature_get_temperature(const TempChannelState* state,
                                       TempUnit                unit,
                                       float*                  out_temperature)
{
    if (!state || !out_temperature) {
        return TEMP_ERR_INVALID_ARG;
    }
    if (!state->reading_valid) {
        return TEMP_ERR_INVALID_READING;
    }

    float temp_c = (float)state->temperature_mdegC / 1000.0f;
    if (unit == TEMP_UNIT_FAHRENHEIT) {
        *out_temperature = temp_c * 9.0f / 5.0f + 32.0f;
    } else {
        *out_temperature = temp_c;
    }
    return TEMP_OK;
}

/* ---------- Runtime offset ---------------------------------------------- */

TempStatus temperature_set_offset(TempChannelState* state, int32_t offset_mdegC)
{
    if (!state) { return TEMP_ERR_INVALID_ARG; }
    state->runtime_offset_mdegC = offset_mdegC;
    return TEMP_OK;
}

/* ---------- Alarm configuration ----------------------------------------- */

TempStatus temperature_set_alarm(TempChannelState* state,
                                 int32_t           alarm_threshold_mdegC,
                                 int32_t           hysteresis_mdegC)
{
    if (!state) { return TEMP_ERR_INVALID_ARG; }
    state->alarm_threshold_mdegC = alarm_threshold_mdegC;
    state->alarm_hyst_mdegC      = hysteresis_mdegC;
    return TEMP_OK;
}

/* ---------- Reset ------------------------------------------------------- */

TempStatus temperature_reset(TempChannelState* state)
{
    if (!state) { return TEMP_ERR_INVALID_ARG; }
    TempChannelState zero = {0};
    *state = zero;
    return TEMP_OK;
}
