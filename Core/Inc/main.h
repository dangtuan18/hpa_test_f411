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
#define B1_Pin GPIO_PIN_13
#define B1_GPIO_Port GPIOC
#define USART_TX_Pin GPIO_PIN_2
#define USART_TX_GPIO_Port GPIOA
#define USART_RX_Pin GPIO_PIN_3
#define USART_RX_GPIO_Port GPIOA
#define AD5260_CS_CGHV100F2_Pin GPIO_PIN_4
#define AD5260_CS_CGHV100F2_GPIO_Port GPIOA
#define LD2_Pin GPIO_PIN_5
#define LD2_GPIO_Port GPIOA
#define VD_EN_1_Pin GPIO_PIN_0
#define VD_EN_1_GPIO_Port GPIOB
#define VD_EN_2_Pin GPIO_PIN_1
#define VD_EN_2_GPIO_Port GPIOB
#define TEMP_SCL_Pin GPIO_PIN_10
#define TEMP_SCL_GPIO_Port GPIOB
#define AD5260_CS_CMPA601_Pin GPIO_PIN_12
#define AD5260_CS_CMPA601_GPIO_Port GPIOB
#define EN_PULSE_Pin GPIO_PIN_6
#define EN_PULSE_GPIO_Port GPIOC
#define RF_IN_ALERT_Pin GPIO_PIN_7
#define RF_IN_ALERT_GPIO_Port GPIOC
#define RF_IN_CONVST_Pin GPIO_PIN_8
#define RF_IN_CONVST_GPIO_Port GPIOC
#define RF_IN_SDA_Pin GPIO_PIN_9
#define RF_IN_SDA_GPIO_Port GPIOC
#define RF_IN_SCL_Pin GPIO_PIN_8
#define RF_IN_SCL_GPIO_Port GPIOA
#define KDCS_TX_Pin GPIO_PIN_9
#define KDCS_TX_GPIO_Port GPIOA
#define KDCS_RX_Pin GPIO_PIN_10
#define KDCS_RX_GPIO_Port GPIOA
#define AD5260_CS_4_Pin GPIO_PIN_11
#define AD5260_CS_4_GPIO_Port GPIOA
#define AD5260_CS_5_Pin GPIO_PIN_12
#define AD5260_CS_5_GPIO_Port GPIOA
#define TMS_Pin GPIO_PIN_13
#define TMS_GPIO_Port GPIOA
#define TCK_Pin GPIO_PIN_14
#define TCK_GPIO_Port GPIOA
#define AD5260_CS_6_Pin GPIO_PIN_15
#define AD5260_CS_6_GPIO_Port GPIOA
#define AD5260_CS_HMC996_Pin GPIO_PIN_10
#define AD5260_CS_HMC996_GPIO_Port GPIOC
#define AD5260_CS_CGHV130F4_Pin GPIO_PIN_11
#define AD5260_CS_CGHV130F4_GPIO_Port GPIOC
#define TEMP_SDA_Pin GPIO_PIN_3
#define TEMP_SDA_GPIO_Port GPIOB
#define RF_OUT_SCL_Pin GPIO_PIN_6
#define RF_OUT_SCL_GPIO_Port GPIOB
#define RF_OUT_SDA_Pin GPIO_PIN_7
#define RF_OUT_SDA_GPIO_Port GPIOB
#define RF_OUT_CONVST_Pin GPIO_PIN_8
#define RF_OUT_CONVST_GPIO_Port GPIOB
#define RF_OUT_ALERT_Pin GPIO_PIN_9
#define RF_OUT_ALERT_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
