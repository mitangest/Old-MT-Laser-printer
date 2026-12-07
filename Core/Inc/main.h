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
#define LIMIT_Y_Pin GPIO_PIN_2
#define LIMIT_Y_GPIO_Port GPIOE
#define KEY2_Pin GPIO_PIN_5
#define KEY2_GPIO_Port GPIOA
#define KEY1_Pin GPIO_PIN_6
#define KEY1_GPIO_Port GPIOA
#define KEY5_Pin GPIO_PIN_7
#define KEY5_GPIO_Port GPIOA
#define LIMIT_X_Pin GPIO_PIN_4
#define LIMIT_X_GPIO_Port GPIOC
#define KEY6_Pin GPIO_PIN_5
#define KEY6_GPIO_Port GPIOC
#define KEY4_Pin GPIO_PIN_0
#define KEY4_GPIO_Port GPIOB
#define KEY3_Pin GPIO_PIN_1
#define KEY3_GPIO_Port GPIOB
#define M2_UART_TX_Pin GPIO_PIN_10
#define M2_UART_TX_GPIO_Port GPIOB
#define LED_G_Pin GPIO_PIN_15
#define LED_G_GPIO_Port GPIOA
#define M2_UART_RX_Pin GPIO_PIN_11
#define M2_UART_RX_GPIO_Port GPIOC
#define M3_TX_Pin GPIO_PIN_12
#define M3_TX_GPIO_Port GPIOC
#define M3_RX_Pin GPIO_PIN_2
#define M3_RX_GPIO_Port GPIOD
#define ESP_UART_TX_Pin GPIO_PIN_5
#define ESP_UART_TX_GPIO_Port GPIOD
#define ESP_UART_RX_Pin GPIO_PIN_6
#define ESP_UART_RX_GPIO_Port GPIOD
#define M1_UART_TX_Pin GPIO_PIN_6
#define M1_UART_TX_GPIO_Port GPIOB
#define M1_UART_RX_Pin GPIO_PIN_7
#define M1_UART_RX_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */
/* M2: USART3 (PB10=TX, PC11=RX, AF7); M3: UART5 (PC12=TX, PD2=RX, AF8); 原 PB11/PC6/PC7 已释放 */
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
