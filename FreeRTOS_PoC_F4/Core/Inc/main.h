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

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define TOUCH_INT_Pin GPIO_PIN_2
#define TOUCH_INT_GPIO_Port GPIOF
#define TOUCH_INT_EXTI_IRQn EXTI2_IRQn
#define LIGHT_SENSOR_Pin GPIO_PIN_8
#define LIGHT_SENSOR_GPIO_Port GPIOF
#define LED_0_Pin GPIO_PIN_9
#define LED_0_GPIO_Port GPIOF
#define LED_1_Pin GPIO_PIN_10
#define LED_1_GPIO_Port GPIOF
#define DBG0_Pin GPIO_PIN_0
#define DBG0_GPIO_Port GPIOC
#define DBG1_Pin GPIO_PIN_1
#define DBG1_GPIO_Port GPIOC
#define DBG2_Pin GPIO_PIN_2
#define DBG2_GPIO_Port GPIOC
#define DBG3_Pin GPIO_PIN_3
#define DBG3_GPIO_Port GPIOC
#define LCD_BL_PWM_Pin GPIO_PIN_6
#define LCD_BL_PWM_GPIO_Port GPIOA
#define SPI1_CS_Pin GPIO_PIN_14
#define SPI1_CS_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
