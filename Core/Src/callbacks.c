/**
 * @file callbacks.c
 * @brief Application interrupt handling and HAL callbacks.
 * @author papaj-23
 */

#include "adc.h"
#include "app_tasks.h"
#include "i2c.h"
#include "inverter.h"
#include "spi.h"
#include "usart.h"

#define ADC_DIFFERENTIAL_MIDPOINT 2048

static void NotifyTaskFromISR(TaskHandle_t task, uint32_t event)
{
    if (task != NULL && xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
    {
        BaseType_t woken = pdFALSE;
        xTaskNotifyFromISR(task, event, eSetBits, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

void EXTI15_10_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(ENC_BTN_Pin);
    HAL_GPIO_EXTI_IRQHandler(RUN_STOP_BTN_Pin);
}

void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    if (pin == ENC_BTN_Pin)
    {
        NotifyTaskFromISR(uiTaskHandle, BUTTON_EDGE);
    }
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *spi)
{
    if (spi == &hspi1)
    {
        NotifyTaskFromISR(oledTaskHandle, DMA_DONE);
    }
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *spi)
{
    if (spi == &hspi1)
    {
        NotifyTaskFromISR(oledTaskHandle, DMA_ERROR);
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *uart)
{
    if (uart == &huart2)
    {
        NotifyTaskFromISR(debugTaskHandle, DMA_DONE);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *uart)
{
    if (uart == &huart2)
    {
        NotifyTaskFromISR(debugTaskHandle, DMA_ERROR);
    }
}

void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *i2c)
{
    if (i2c == &hi2c1)
    {
        NotifyTaskFromISR(framTaskHandle, DMA_DONE);
    }
}

void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef *i2c)
{
    if (i2c == &hi2c1)
    {
        NotifyTaskFromISR(framTaskHandle, DMA_DONE);
    }
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *i2c)
{
    if (i2c == &hi2c1)
    {
        NotifyTaskFromISR(framTaskHandle, DMA_ERROR);
    }
}

void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef *adc)
{
    static bool firstSequence = true;

    if (adc != &hadc1)
    {
        return;
    }
    if (firstSequence)
    {
        firstSequence = false;
        return;
    }

    const InverterSamples_t samples = {
        .vdc    = (int32_t)HAL_ADCEx_InjectedGetValue(adc, ADC_INJECTED_RANK_1) - ADC_DIFFERENTIAL_MIDPOINT,
        .i_n    = (int32_t)HAL_ADCEx_InjectedGetValue(adc, ADC_INJECTED_RANK_2) - ADC_DIFFERENTIAL_MIDPOINT,
        .i_main = (int32_t)HAL_ADCEx_InjectedGetValue(adc, ADC_INJECTED_RANK_3) - ADC_DIFFERENTIAL_MIDPOINT,
        .i_aux  = (int32_t)HAL_ADCEx_InjectedGetValue(adc, ADC_INJECTED_RANK_4) - ADC_DIFFERENTIAL_MIDPOINT,
    };
    Inverter_OnSamplesFromISR(&samples);
}


void vApplicationStackOverflowHook(TaskHandle_t task, char *taskName)
{
    (void)task;
    (void)taskName;
    Error_Handler();
}
