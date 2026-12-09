/**
 * @file debug_uart.c
 * @brief Queued debug output over UART DMA.
 * @author papaj-23
 */

#include "debug_uart.h"

#include "app_tasks.h"
#include "queue.h"
#include "usart.h"

#include <string.h>

#define DEBUG_QUEUE_LENGTH   8
#define DEBUG_MESSAGE_LENGTH 96
#define DEBUG_STACK_WORDS    256

typedef struct
{
    uint16_t length;
    char text[DEBUG_MESSAGE_LENGTH];
} DebugMessage_t;

static QueueHandle_t debugQueue;
static StaticQueue_t queueControlBlock;
static uint8_t queueStorage[DEBUG_QUEUE_LENGTH * sizeof(DebugMessage_t)];
TaskHandle_t debugTaskHandle;
static StaticTask_t debugTaskStorage;
static StackType_t debugTaskStack[DEBUG_STACK_WORDS];

static void DebugTask(void *argument)
{
    DebugMessage_t message;

    for (;;)
    {
        xQueueReceive(debugQueue, &message, portMAX_DELAY);
        if (HAL_UART_Transmit_DMA(&huart2, (uint8_t *)message.text, message.length) != HAL_OK)
        {
            continue;
        }

        uint32_t events;
        xTaskNotifyWait(0, DMA_DONE | DMA_ERROR, &events, portMAX_DELAY);
        if ((events & DMA_ERROR) != 0U && HAL_UART_AbortTransmit(&huart2) != HAL_OK)
        {
            Error_Handler();
        }
    }
}

void Debug_Init(void)
{
    debugQueue = xQueueCreateStatic(DEBUG_QUEUE_LENGTH, sizeof(DebugMessage_t),
                                    queueStorage, &queueControlBlock);
    debugTaskHandle = xTaskCreateStatic(DebugTask, "debug", DEBUG_STACK_WORDS, NULL,
                                        tskIDLE_PRIORITY + 1U, debugTaskStack, &debugTaskStorage);
    if (debugQueue == NULL || debugTaskHandle == NULL)
    {
        Error_Handler();
    }
}

void Debug_Write(const char *text)
{
    DebugMessage_t message = {0};
    while (message.length < sizeof(message.text) && text[message.length] != '\0')
    {
        message.length++;
    }
    if (message.length != 0U)
    {
        memcpy(message.text, text, message.length);
        xQueueSend(debugQueue, &message, 0);
    }
}

