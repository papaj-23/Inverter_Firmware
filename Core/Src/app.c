/**
 * @file app.c
 * @brief Application startup and scheduler launch.
 * @author papaj-23
 */

#include "app.h"
#include "app_tasks.h"
#include "debug_uart.h"
#include "inverter.h"
#include "oled.h"
#include "tim.h"

void App_Start(void)
{

    if (HAL_GPIO_ReadPin(DRV_DIS_GPIO_Port, DRV_DIS_Pin) != GPIO_PIN_SET ||
        HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL) != HAL_OK ||
        HAL_TIM_PWM_Start(&htim16, TIM_CHANNEL_1) != HAL_OK )   
    {
        Error_Handler();
    }

    Debug_Init();
    Oled_Init();
    Ui_Init();
    Fram_Init();
    Debug_Write("Inverter firmware | FreeRTOS ready\r\n");

    Inverter_StartAcquisition();
    vTaskStartScheduler();
    Error_Handler();
}
