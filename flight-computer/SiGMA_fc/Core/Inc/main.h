/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#include "stm32f4xx_hal.h"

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
#define LED_STATUS_Pin GPIO_PIN_13
#define LED_STATUS_GPIO_Port GPIOC
#define PWM_SRV1_Pin GPIO_PIN_0
#define PWM_SRV1_GPIO_Port GPIOB
#define PWM_SRV2_Pin GPIO_PIN_1
#define PWM_SRV2_GPIO_Port GPIOB
#define CORTE_SERVOS_Pin GPIO_PIN_10
#define CORTE_SERVOS_GPIO_Port GPIOB
#define SD_CS_Pin GPIO_PIN_12
#define SD_CS_GPIO_Port GPIOB
#define IMU_RST_Pin GPIO_PIN_8
#define IMU_RST_GPIO_Port GPIOA
#define RADIO_RST_Pin GPIO_PIN_15
#define RADIO_RST_GPIO_Port GPIOA
#define GPS_PPS_Pin GPIO_PIN_3
#define GPS_PPS_GPIO_Port GPIOB
#define GPS_PPS_EXTI_IRQn EXTI3_IRQn
#define PWM_SRV3_Pin GPIO_PIN_5
#define PWM_SRV3_GPIO_Port GPIOB
#define BZ_CTRL_Pin GPIO_PIN_9
#define BZ_CTRL_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
