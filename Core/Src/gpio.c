/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.c
  * @brief   This file provides code for the configuration
  *          of all used GPIO pins.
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

/* Includes ------------------------------------------------------------------*/
#include "gpio.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/*----------------------------------------------------------------------------*/
/* Configure GPIO                                                             */
/*----------------------------------------------------------------------------*/
/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/** Configure pins as
        * Analog
        * Input
        * Output
        * EVENT_OUT
        * EXTI
*/
void MX_GPIO_Init(void)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(DRV_DIS_GPIO_Port, DRV_DIS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, OLED_RST_Pin|OLED_CS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(OLED_DC_GPIO_Port, OLED_DC_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, PRECHARGE_Pin|BRAKE_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : DRV_DIS_Pin */
  GPIO_InitStruct.Pin = DRV_DIS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(DRV_DIS_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : ENC_BTN_Pin RUN_STOP_BTN_Pin */
  GPIO_InitStruct.Pin = ENC_BTN_Pin|RUN_STOP_BTN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PA6 */
  GPIO_InitStruct.Pin = GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : OLED_RST_Pin OLED_CS_Pin */
  GPIO_InitStruct.Pin = OLED_RST_Pin|OLED_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : OLED_DC_Pin */
  GPIO_InitStruct.Pin = OLED_DC_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(OLED_DC_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : PRECHARGE_Pin BRAKE_Pin */
  GPIO_InitStruct.Pin = PRECHARGE_Pin|BRAKE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 10, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

}

/* USER CODE BEGIN 2 */

static void Oled_GpioOutputInit(GPIO_TypeDef *port, uint16_t pin, uint32_t pull,
                                GPIO_PinState level)
{
  GPIO_InitTypeDef config = {
    .Pin = pin,
    .Mode = GPIO_MODE_OUTPUT_PP,
    .Pull = pull,
    .Speed = GPIO_SPEED_FREQ_LOW,
  };

  HAL_GPIO_WritePin(port, pin, level);
  HAL_GPIO_Init(port, &config);
}

void Oled_GpioDcInit(void)
{
  Oled_GpioOutputInit(OLED_DC_GPIO_Port, OLED_DC_Pin, GPIO_NOPULL, GPIO_PIN_RESET);
}

void Oled_GpioDcDeInit(void)
{
  HAL_GPIO_DeInit(OLED_DC_GPIO_Port, OLED_DC_Pin);
}

void Oled_GpioResetInit(void)
{
  Oled_GpioOutputInit(OLED_RST_GPIO_Port, OLED_RST_Pin, GPIO_PULLUP, GPIO_PIN_SET);
}

void Oled_GpioResetDeInit(void)
{
  HAL_GPIO_DeInit(OLED_RST_GPIO_Port, OLED_RST_Pin);
}

void Oled_GpioCsInit(void)
{
  Oled_GpioOutputInit(OLED_CS_GPIO_Port, OLED_CS_Pin, GPIO_PULLUP, GPIO_PIN_SET);
}

void Oled_GpioCsDeInit(void)
{
  HAL_GPIO_DeInit(OLED_CS_GPIO_Port, OLED_CS_Pin);
}

/* USER CODE END 2 */
