/**
 * @file oled.c
 * @brief OLED rendering, frame transfer, and idle sleep.
 * @author papaj-23
 */

#include "oled.h"

#include "app_tasks.h"
#include "debug_uart.h"
#include "driver_ssd1309_interface.h"
#include "main.h"
#include "semphr.h"
#include "timers.h"
#include <string.h>

#define OLED_STACK_WORDS 384
#define OLED_LINE_LENGTH 22
#define OLED_IDLE_TIMEOUT_MS 60000U
#define OLED_RETRY_MS 100U

static ssd1309_handle_t oled;
static SemaphoreHandle_t framebufferMutex;
static StaticSemaphore_t framebufferMutexStorage;
static TimerHandle_t idleTimer;
TaskHandle_t oledTaskHandle;
static StaticTask_t oledTaskStorage;
static StackType_t oledTaskStack[OLED_STACK_WORDS];
static bool displayReady;
static volatile bool displayOn = true;

static uint8_t DisplayConfigure(void)
{
    DRIVER_SSD1309_LINK_IIC_INIT(&oled, ssd1309_interface_iic_init);
    DRIVER_SSD1309_LINK_IIC_DEINIT(&oled, ssd1309_interface_iic_deinit);
    DRIVER_SSD1309_LINK_IIC_WRITE(&oled, ssd1309_interface_iic_write);
    DRIVER_SSD1309_LINK_SPI_INIT(&oled, ssd1309_interface_spi_init);
    DRIVER_SSD1309_LINK_SPI_DEINIT(&oled, ssd1309_interface_spi_deinit);
    DRIVER_SSD1309_LINK_SPI_WRITE_COMMAND(&oled, ssd1309_interface_spi_write_cmd);
    DRIVER_SSD1309_LINK_SPI_COMMAND_DATA_GPIO_INIT(&oled, ssd1309_interface_spi_cmd_data_gpio_init);
    DRIVER_SSD1309_LINK_SPI_COMMAND_DATA_GPIO_DEINIT(&oled, ssd1309_interface_spi_cmd_data_gpio_deinit);
    DRIVER_SSD1309_LINK_SPI_COMMAND_DATA_GPIO_WRITE(&oled, ssd1309_interface_spi_cmd_data_gpio_write);
    DRIVER_SSD1309_LINK_RESET_GPIO_INIT(&oled, ssd1309_interface_reset_gpio_init);
    DRIVER_SSD1309_LINK_RESET_GPIO_DEINIT(&oled, ssd1309_interface_reset_gpio_deinit);
    DRIVER_SSD1309_LINK_RESET_GPIO_WRITE(&oled, ssd1309_interface_reset_gpio_write);
    DRIVER_SSD1309_LINK_DELAY_MS(&oled, ssd1309_interface_delay_ms);
    DRIVER_SSD1309_LINK_DEBUG_PRINT(&oled, ssd1309_interface_debug_print);

    if (ssd1309_set_interface(&oled, SSD1309_INTERFACE_SPI) != 0U)
    {
        return 1U;
    }

    if (ssd1309_init(&oled) != 0U)
    {
        return 1U;
    }

    if (ssd1309_set_display_clock(&oled, 7, 0) != 0U)
    {
        return 1U;
    }

    if (ssd1309_set_segment_remap(&oled, SSD1309_SEGMENT_COLUMN_ADDRESS_127) != 0U)
    {
        return 1U;
    }

    if (ssd1309_set_scan_direction(&oled, SSD1309_SCAN_DIRECTION_COMN_1_START) != 0U)
    {
        return 1U;
    }

    if (ssd1309_set_contrast(&oled, 0xAF) != 0U)
    {
        return 1U;
    }

    if (ssd1309_set_precharge_period(&oled, 4, 4) != 0U)
    {
        return 1U;
    }

    if (ssd1309_set_memory_addressing_mode(&oled, SSD1309_MEMORY_ADDRESSING_MODE_VERTICAL) != 0U)
    {
        return 1U;
    }

    if (ssd1309_set_display(&oled, SSD1309_DISPLAY_ON) != 0U)
    {
        return 1U;
    }

    return 0U;
}

static bool DisplayTransmitFrame(void)
{
    /* Vertical addressing walks the eight pages of gram[x] before advancing x. */
    uint8_t window[] = {0x21, 0, 127, 0x22, 0, 7};
    if (ssd1309_write_cmd(&oled, window, sizeof(window)) != 0)
    {
        return false;
    }
    
    oled.spi_cmd_data_gpio_write(GPIO_PIN_SET);
    if (oled.spi_write_cmd((uint8_t*)oled.gram, sizeof(oled.gram)) != 0)
    {
        return false;
    }

    return true;
}

static void DisplaySleep(TimerHandle_t timer)
{
    if (timer == idleTimer)
    xTaskNotify(oledTaskHandle, OLED_IDLE_TIMEOUT, eSetBits);
}

static void DisplayTask(void *argument)
{
    (void)argument;
    while (DisplayConfigure() != 0U)
    {
        Debug_Write("OLED init failed\r\n");
        vTaskDelay(pdMS_TO_TICKS(250));
    }

    xSemaphoreTake(framebufferMutex, portMAX_DELAY);
    displayReady = true;
    xSemaphoreGive(framebufferMutex);

    if (idleTimer == NULL || xTimerStart(idleTimer, pdMS_TO_TICKS(1000)) != pdPASS)
    {
        Error_Handler();
    }

    uint32_t retryEvent = 0U;
    for (;;)
    {
        uint32_t events = 0U;
        TickType_t wait = retryEvent != 0U ? pdMS_TO_TICKS(OLED_RETRY_MS) : portMAX_DELAY;
        xTaskNotifyWait(0U, UINT32_MAX, &events, wait);

        uint32_t actions = events | retryEvent;
        retryEvent = 0U;

        bool encoderMoved = (actions & OLED_ENCODER_MOVED) != 0U;
        if (encoderMoved)
        {
            if (!displayOn)
            {
                if (ssd1309_set_display(&oled, SSD1309_DISPLAY_ON) != 0U)
                {
                    Debug_Write("Failed to wake up OLED\r\n");
                    retryEvent |= OLED_ENCODER_MOVED;
                }
                else
                {
                    displayOn = true;
                }
            }
            if(xTimerReset(idleTimer, pdMS_TO_TICKS(1000)) != pdPASS)
            {
                Debug_Write("Failed to reset oled sleep timer\r\n");
                retryEvent |= OLED_ENCODER_MOVED;
            }
        }
        
        if (!encoderMoved && (actions & OLED_IDLE_TIMEOUT) != 0U &&
            xTimerIsTimerActive(idleTimer) == pdFALSE)
        {
            displayOn = false;
            if (ssd1309_set_display(&oled, SSD1309_DISPLAY_OFF) != 0U)
            {
                Debug_Write("Failed to sleep OLED\r\n");
                retryEvent |= OLED_IDLE_TIMEOUT;
            }
            continue;
        }

        uint32_t frameTrigger = displayOn ? FRAME_READY : OLED_ENCODER_MOVED;
        if ((actions & frameTrigger) == 0U)
        {
            continue;
        }

        xSemaphoreTake(framebufferMutex, portMAX_DELAY);
        const bool sent = DisplayTransmitFrame();
        xSemaphoreGive(framebufferMutex);

        if (!sent)
        {
            Debug_Write("OLED transfer failed\r\n");
            retryEvent |= frameTrigger;
        }
    }
}

static void DrawLine(uint8_t y, char *line)
{
    ssd1309_gram_write_string(&oled, 0, y, line, (uint16_t)strlen(line), 1, SSD1309_FONT_12);
}

static char *WriteDecimal(char *out, uint32_t value)
{
    char digits[10];
    size_t count = 0;
    do
    {
        digits[count++] = (char)('0' + value % 10U);
        value /= 10U;
    } while (value != 0U);
    while (count != 0U)
    {
        *out++ = digits[--count];
    }
    return out;
}

static void DrawReading(uint8_t y, const char *label, int32_t milliUnits, const char *unit,
                        uint8_t decimalPlaces, bool valid)
{
    char line[OLED_LINE_LENGTH];
    const size_t labelLength = strlen(label);
    memcpy(line, label, labelLength);
    memset(line + labelLength, ' ', 7U - labelLength);
    char *end = line + 7;

    if (valid)
    {
        const uint32_t magnitude = milliUnits < 0 ? 0U - (uint32_t)milliUnits : (uint32_t)milliUnits;
        const uint32_t scale = decimalPlaces == 2U ? 100U : 10U;
        const uint32_t divisor = 1000U / scale;
        const uint32_t rounded = (magnitude + divisor / 2U) / divisor;
        const uint32_t fraction = rounded % scale;
        if (milliUnits < 0 && rounded != 0U)
        {
            *end++ = '-';
        }
        end = WriteDecimal(end, rounded / scale);
        *end++ = '.';
        if (decimalPlaces == 2U)
        {
            *end++ = (char)('0' + fraction / 10U);
        }
        *end++ = (char)('0' + fraction % 10U);
    }
    else
    {
        *end++ = '-';
        *end++ = '-';
    }
    *end++ = ' ';
    *end = '\0';
    strncat(end, unit, sizeof(line) - (size_t)(end - line) - 1U);
    DrawLine(y, line);
}

void Oled_Init(void)
{
    framebufferMutex = xSemaphoreCreateMutexStatic(&framebufferMutexStorage);
    idleTimer = xTimerCreate("sleep timer", pdMS_TO_TICKS(OLED_IDLE_TIMEOUT_MS),
                                                pdFALSE, NULL, DisplaySleep);
    oledTaskHandle = xTaskCreateStatic(DisplayTask, "oled", OLED_STACK_WORDS, NULL,
                                       tskIDLE_PRIORITY + 2U, oledTaskStack, &oledTaskStorage);
    if (framebufferMutex == NULL || oledTaskHandle == NULL)
    {
        Error_Handler();
    }
}

bool Oled_AcceptInput(void)
{
    bool wasOn = displayOn;
    xTaskNotify(oledTaskHandle, OLED_ENCODER_MOVED, eSetBits);
    return wasOn;
}

bool Oled_PublishFrame(uint16_t frequencyHz, const char *status,
                       const InverterMeasurements_t *measurements)
{
    if (xSemaphoreTake(framebufferMutex, 0) != pdTRUE)
    {
        return false;
    }
    if (!displayReady)
    {
        xSemaphoreGive(framebufferMutex);
        return false;
    }

    bool valid = measurements != NULL;
    InverterMeasurements_t readings = valid ? *measurements : (InverterMeasurements_t){0};
    char line[OLED_LINE_LENGTH] = "F ";
    char *end = line + 2;
    if (frequencyHz < 10U)
    {
        *end++ = ' ';
    }
    end = WriteDecimal(end, frequencyHz);
    memcpy(end, " Hz  ", sizeof(" Hz  "));
    strncat(end, status, sizeof(line) - (size_t)(end - line) - sizeof(" Hz  "));

    memset(oled.gram, 0, sizeof(oled.gram));
    DrawLine(0, line);
    DrawReading(13, "VDC", readings.vdc_mv, "V", 1U, valid);
    DrawReading(26, "I MAIN", readings.i_main_ma, "A RMS", 2U, valid && readings.current_rms_valid);
    DrawReading(39, "I AUX", readings.i_aux_ma, "A RMS", 2U, valid && readings.current_rms_valid);
    DrawReading(51, "I N", readings.i_n_ma, "A RMS", 2U, valid && readings.current_rms_valid);
    xSemaphoreGive(framebufferMutex);
    xTaskNotify(oledTaskHandle, FRAME_READY, eSetBits);
    return true;
}

