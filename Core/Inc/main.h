/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32u5xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define AUDIO_ENABLE_Pin GPIO_PIN_3
#define AUDIO_ENABLE_GPIO_Port GPIOE
#define COM1_DE_Pin GPIO_PIN_4
#define COM1_DE_GPIO_Port GPIOE
#define COM1_TX_Pin GPIO_PIN_0
#define COM1_TX_GPIO_Port GPIOF
#define COM1_RX_Pin GPIO_PIN_1
#define COM1_RX_GPIO_Port GPIOF
#define PW_LEDB_Pin GPIO_PIN_4
#define PW_LEDB_GPIO_Port GPIOA
#define PW_SW_Pin GPIO_PIN_5
#define PW_SW_GPIO_Port GPIOA
#define PW_SW_EXTI_IRQn EXTI5_IRQn
#define PW_LEDG_Pin GPIO_PIN_7
#define PW_LEDG_GPIO_Port GPIOA
#define PW_LEDR_Pin GPIO_PIN_0
#define PW_LEDR_GPIO_Port GPIOB
#define LCD_BL_CTRL_Pin GPIO_PIN_1
#define LCD_BL_CTRL_GPIO_Port GPIOB
#define TP_IRQ_Pin GPIO_PIN_1
#define TP_IRQ_GPIO_Port GPIOG
#define TP_IRQ_EXTI_IRQn EXTI1_IRQn
#define LCD_DISP_EN_Pin GPIO_PIN_15
#define LCD_DISP_EN_GPIO_Port GPIOE
#define BOOTSEL_Pin GPIO_PIN_3
#define BOOTSEL_GPIO_Port GPIOH
#define BUZZER_Pin GPIO_PIN_8
#define BUZZER_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
