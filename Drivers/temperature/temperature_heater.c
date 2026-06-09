/**
  ******************************************************************************
  * @file    temperature_heater.c
  * @brief   Heater bang-bang control and fault detection.
  ******************************************************************************
  */
#include "drv_temperature.h"

/* ---------- Heater control logic for one channel ------------------------ */

void temperature_heater_process(TempChannelState* st, const TempConfig* config,
                                uint32_t timestamp_ms, TempChannel ch)
{
    (void)ch;

    /* Overtemperature latches heater off in normal control mode. */
    if (st->overtemp_flag) {
        st->heater_output  = 0;
        st->heater_enabled = false;
        st->heater_fault   = true;
        return;
    }

    /* Preconditions that force output to 0 */
    if (st->heater_fault || !st->heater_enabled || !st->reading_valid) {
        st->heater_output = 0;
        return;
    }

    /* Bang-bang control */
    uint8_t prev_output = st->heater_output;

    if (st->temperature_mdegC < st->setpoint_mdegC) {
        st->heater_output = 1;
    } else {
        st->heater_output = 0;
    }

    /* Track heater-on transition for fault detection */
    if (prev_output == 0 && st->heater_output == 1) {
        st->heater_on_since_ms      = timestamp_ms;
        st->temp_at_heater_on_mdegC = st->temperature_mdegC;
    }

    /* Fault detection: temp must rise within window while heater is on */
    if (st->heater_output == 1) {
        uint32_t elapsed = timestamp_ms - st->heater_on_since_ms;
        if (elapsed >= config->heater_fault_window_ms) {
            int32_t rise = st->temperature_mdegC -
                           st->temp_at_heater_on_mdegC;
            if (rise < config->heater_min_rise_mdegC) {
                st->heater_fault   = true;
                st->heater_output  = 0;
                st->heater_enabled = false;
            } else {
                /* Reset snapshot for next evaluation cycle */
                st->heater_on_since_ms      = timestamp_ms;
                st->temp_at_heater_on_mdegC = st->temperature_mdegC;
            }
        }
    }
}
