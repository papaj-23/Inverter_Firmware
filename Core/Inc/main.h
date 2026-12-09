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
#include "stm32g4xx_hal.h"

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
#define DRV_DIS_Pin GPIO_PIN_13
#define DRV_DIS_GPIO_Port GPIOC
#define ENC_BTN_Pin GPIO_PIN_14
#define ENC_BTN_GPIO_Port GPIOC
#define ENC_BTN_EXTI_IRQn EXTI15_10_IRQn
#define RUN_STOP_BTN_Pin GPIO_PIN_15
#define RUN_STOP_BTN_GPIO_Port GPIOC
#define RUN_STOP_BTN_EXTI_IRQn EXTI15_10_IRQn
#define VDC_IN__Pin GPIO_PIN_0
#define VDC_IN__GPIO_Port GPIOA
#define VDC_IN_A1_Pin GPIO_PIN_1
#define VDC_IN_A1_GPIO_Port GPIOA
#define N_IN__Pin GPIO_PIN_2
#define N_IN__GPIO_Port GPIOA
#define N_IN_A3_Pin GPIO_PIN_3
#define N_IN_A3_GPIO_Port GPIOA
#define TEMP_ADC_Pin GPIO_PIN_4
#define TEMP_ADC_GPIO_Port GPIOA
#define AUX_IN__Pin GPIO_PIN_0
#define AUX_IN__GPIO_Port GPIOB
#define MAIN_IN__Pin GPIO_PIN_1
#define MAIN_IN__GPIO_Port GPIOB
#define OLED_RST_Pin GPIO_PIN_2
#define OLED_RST_GPIO_Port GPIOB
#define OLED_CS_Pin GPIO_PIN_10
#define OLED_CS_GPIO_Port GPIOB
#define AUX_IN_B11_Pin GPIO_PIN_11
#define AUX_IN_B11_GPIO_Port GPIOB
#define MAIN_IN_B12_Pin GPIO_PIN_12
#define MAIN_IN_B12_GPIO_Port GPIOB
#define MAIN_OUTB_Pin GPIO_PIN_13
#define MAIN_OUTB_GPIO_Port GPIOB
#define AUX_OUTB_Pin GPIO_PIN_14
#define AUX_OUTB_GPIO_Port GPIOB
#define N_OUTB_Pin GPIO_PIN_15
#define N_OUTB_GPIO_Port GPIOB
#define MAIN_OUTA_Pin GPIO_PIN_8
#define MAIN_OUTA_GPIO_Port GPIOA
#define AUX_OUTA_Pin GPIO_PIN_9
#define AUX_OUTA_GPIO_Port GPIOA
#define N_OUTA_Pin GPIO_PIN_10
#define N_OUTA_GPIO_Port GPIOA
#define OLED_DC_Pin GPIO_PIN_11
#define OLED_DC_GPIO_Port GPIOA
#define STATUS_LED_PWM_Pin GPIO_PIN_12
#define STATUS_LED_PWM_GPIO_Port GPIOA
#define ENC__Pin GPIO_PIN_4
#define ENC__GPIO_Port GPIOB
#define ENC_B5_Pin GPIO_PIN_5
#define ENC_B5_GPIO_Port GPIOB
#define PRECHARGE_Pin GPIO_PIN_6
#define PRECHARGE_GPIO_Port GPIOB
#define BRAKE_Pin GPIO_PIN_7
#define BRAKE_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
