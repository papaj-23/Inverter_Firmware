/**
 * @file fram.c
 * @brief FRAM task setup.
 * @author papaj-23
 */

#include "app_tasks.h"
#include "main.h"

#define FRAM_STACK_WORDS 256

TaskHandle_t framTaskHandle;
static StaticTask_t framTaskStorage;
static StackType_t framTaskStack[FRAM_STACK_WORDS];

static void FramTask(void *argument)
{
    for (;;)
    {
        /* Future HAL_I2C_Mem_Read_DMA / Mem_Write_DMA requests belong here. */
        xTaskNotifyWait(0, DMA_DONE | DMA_ERROR, NULL, portMAX_DELAY);
    }
}

void Fram_Init(void)
{
    framTaskHandle = xTaskCreateStatic(FramTask, "fram", FRAM_STACK_WORDS, NULL,
                                       tskIDLE_PRIORITY + 4U, framTaskStack, &framTaskStorage);
    if (framTaskHandle == NULL)
    {
        Error_Handler();
    }
}
