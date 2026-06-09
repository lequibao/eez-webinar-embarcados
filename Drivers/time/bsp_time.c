/**
  ******************************************************************************
  * @file    bsp_time.c
  * @brief   Board-support for VBAT ADC acquisition
  ******************************************************************************
  */
#include "bsp_time.h"

/**
  * @brief  Read raw ADC counts from the internal VBAT/4 channel.
  * @note   ADC1 is shared with other channels (e.g. TEMP_2 on CH17).
  *         This function temporarily selects ADC_CHANNEL_VBAT (internal
  *         Vbat/4 divider), performs a single conversion, then restores
  *         the original channel.
  * @note   Blocks for up to BSP_TIME_ADC_TIMEOUT_MS. Do NOT call from ISR.
  * @retval Raw ADC value, or 0 on error.
  */
uint32_t BSP_Time_ReadVbatADC(void)
{
    HAL_StatusTypeDef status;

    /* Run calibration (required on STM32U5 before first conversion) */
    HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);

    /* Select internal VBAT/4 channel on ADC1 rank 1 */
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel      = ADC_CHANNEL_VBAT;
    sConfig.Rank         = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_391CYCLES_5;
    sConfig.SingleDiff   = ADC_SINGLE_ENDED;
    sConfig.OffsetNumber = ADC_OFFSET_NONE;
    sConfig.Offset       = 0;
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        return 0U;
    }

    status = HAL_ADC_Start(&hadc1);
    if (status != HAL_OK)
    {
        return 0U;
    }

    status = HAL_ADC_PollForConversion(&hadc1, BSP_TIME_ADC_TIMEOUT_MS);
    if (status != HAL_OK)
    {
        HAL_ADC_Stop(&hadc1);
        return 0U;
    }

    uint32_t raw = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);

    /* Restore ADC1 to its original channel (TEMP_2 = CH17) */
    sConfig.Channel      = ADC_CHANNEL_17;
    sConfig.SamplingTime = ADC_SAMPLETIME_5CYCLE;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);

    return raw;
}
