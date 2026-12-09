/**
 * Copyright (c) 2015 - present LibDriver All rights reserved
 * 
 * The MIT License (MIT)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE. 
 *
 * @file      driver_ssd1309_interface.c
 * @brief     SSD1309 interface for STM32 SPI DMA
 * @version   1.0.0
 * @author    Shifeng Li
 * @date      2024-10-30
 *
 * <h3>history</h3>
 * <table>
 * <tr><th>Date        <th>Version  <th>Author      <th>Description
 * <tr><td>2024/10/30  <td>1.0      <td>Shifeng Li  <td>first upload
 * </table>
 */

#include "driver_ssd1309_interface.h"

#include "app_tasks.h"
#include "debug_uart.h"
#include "gpio.h"
#include "spi.h"

#include <stdbool.h>

#define SSD1309_SPI_TIMEOUT_MS 25U
#define SSD1309_SPI_DMA_EVENTS (DMA_DONE | DMA_ERROR)
#define SSD1309_DISPLAY_EVENTS (FRAME_READY | OLED_ENCODER_MOVED | OLED_IDLE_TIMEOUT)

/**
 * @brief  interface iic bus init
 * @return status code
 *         - 0 success
 *         - 1 iic init failed
 * @note   none
 */
uint8_t ssd1309_interface_iic_init(void)
{
    return 1U;
}

/**
 * @brief  interface iic bus deinit
 * @return status code
 *         - 0 success
 *         - 1 iic deinit failed
 * @note   none
 */
uint8_t ssd1309_interface_iic_deinit(void)
{
    return 1U;
}

/**
 * @brief     interface iic bus write
 * @param[in] addr iic device write address
 * @param[in] reg iic register address
 * @param[in] *buf pointer to a data buffer
 * @param[in] len length of the data buffer
 * @return    status code
 *            - 0 success
 *            - 1 write failed
 * @note      none
 */
uint8_t ssd1309_interface_iic_write(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len)
{
    return 1U;
}

/**
 * @brief  interface spi bus init
 * @return status code
 *         - 0 success
 *         - 1 spi init failed
 * @note   none
 */
uint8_t ssd1309_interface_spi_init(void)
{
    Oled_GpioCsInit();
    if (HAL_SPI_GetState(&hspi1) == HAL_SPI_STATE_RESET)
    {
        MX_SPI1_Init();
    }
    return HAL_SPI_GetState(&hspi1) == HAL_SPI_STATE_READY ? 0U : 1U;
}

/**
 * @brief  interface spi bus deinit
 * @return status code
 *         - 0 success
 *         - 1 spi deinit failed
 * @note   none
 */
uint8_t ssd1309_interface_spi_deinit(void)
{
    HAL_GPIO_WritePin(OLED_CS_GPIO_Port, OLED_CS_Pin, GPIO_PIN_SET);
    if (HAL_SPI_DeInit(&hspi1) != HAL_OK)
    {
        return 1U;
    }
    Oled_GpioCsDeInit();
    return 0U;
}

/**
 * @brief     interface spi bus write
 * @param[in] *buf pointer to a data buffer
 * @param[in] len length of data buffer
 * @return    status code
 *            - 0 success
 *            - 1 write failed
 * @note      Call from the display task. The buffer must remain valid until return.
 */
uint8_t ssd1309_interface_spi_write_cmd(uint8_t *buf, uint16_t len)
{
    uint32_t events = 0U;
    /* Clear stale DMA events before starting a new transfer. */
    (void)xTaskNotifyWait(0U, UINT32_MAX, &events, 0U);
    uint32_t displayEvents = events & SSD1309_DISPLAY_EVENTS;
    bool complete = false;
    HAL_StatusTypeDef abortStatus = HAL_OK;

    HAL_GPIO_WritePin(OLED_CS_GPIO_Port, OLED_CS_Pin, GPIO_PIN_RESET);
    if (HAL_SPI_Transmit_DMA(&hspi1, buf, len) == HAL_OK)
    {
        TickType_t wait = pdMS_TO_TICKS(SSD1309_SPI_TIMEOUT_MS);
        TimeOut_t timeout;
        vTaskSetTimeOutState(&timeout);

        while (xTaskNotifyWait(0U, UINT32_MAX, &events, wait) == pdTRUE)
        {
            displayEvents |= events & SSD1309_DISPLAY_EVENTS;
            const uint32_t dmaEvents = events & SSD1309_SPI_DMA_EVENTS;
            if (dmaEvents != 0U)
            {
                complete = dmaEvents == DMA_DONE;
                break;
            }
            if (xTaskCheckForTimeOut(&timeout, &wait) == pdTRUE)
            {
                break;
            }
        }

        if (!complete)
        {
            abortStatus = HAL_SPI_Abort(&hspi1);
        }
    }
    HAL_GPIO_WritePin(OLED_CS_GPIO_Port, OLED_CS_Pin, GPIO_PIN_SET);

    if (abortStatus != HAL_OK)
    {
        Error_Handler();
    }

    if (displayEvents != 0U)
    {
        xTaskNotify(xTaskGetCurrentTaskHandle(), displayEvents, eSetBits);
    }

    return complete ? 0U : 1U;
}

/**
 * @brief     interface delay ms
 * @param[in] ms time
 * @note      none
 */
void ssd1309_interface_delay_ms(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

/**
 * @brief     interface print format data
 * @param[in] fmt format data
 * @note      none
 */
void ssd1309_interface_debug_print(const char *const fmt, ...)
{
    Debug_Write(fmt);
}

/**
 * @brief  interface command && data gpio init
 * @return status code
 *         - 0 success
 *         - 1 gpio init failed
 * @note   none
 */
uint8_t ssd1309_interface_spi_cmd_data_gpio_init(void)
{
    Oled_GpioDcInit();
    return 0U;
}

/**
 * @brief  interface command && data gpio deinit
 * @return status code
 *         - 0 success
 *         - 1 gpio deinit failed
 * @note   none
 */
uint8_t ssd1309_interface_spi_cmd_data_gpio_deinit(void)
{
    Oled_GpioDcDeInit();
    return 0U;
}

/**
 * @brief     interface command && data gpio write
 * @param[in] value written value
 * @return    status code
 *            - 0 success
 *            - 1 gpio write failed
 * @note      none
 */
uint8_t ssd1309_interface_spi_cmd_data_gpio_write(uint8_t value)
{
    HAL_GPIO_WritePin(OLED_DC_GPIO_Port, OLED_DC_Pin, value ? GPIO_PIN_SET : GPIO_PIN_RESET);
    return 0U;
}

/**
 * @brief  interface reset gpio init
 * @return status code
 *         - 0 success
 *         - 1 gpio init failed
 * @note   none
 */
uint8_t ssd1309_interface_reset_gpio_init(void)
{
    Oled_GpioResetInit();
    return 0U;
}

/**
 * @brief  interface reset gpio deinit
 * @return status code
 *         - 0 success
 *         - 1 gpio deinit failed
 * @note   none
 */
uint8_t ssd1309_interface_reset_gpio_deinit(void)
{
    Oled_GpioResetDeInit();
    return 0U;
}

/**
 * @brief     interface reset gpio write
 * @param[in] value written value
 * @return    status code
 *            - 0 success
 *            - 1 gpio write failed
 * @note      none
 */
uint8_t ssd1309_interface_reset_gpio_write(uint8_t value)
{
    HAL_GPIO_WritePin(OLED_RST_GPIO_Port, OLED_RST_Pin, value ? GPIO_PIN_SET : GPIO_PIN_RESET);
    return 0U;
}
