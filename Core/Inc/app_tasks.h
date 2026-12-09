/**
 * @file app_tasks.h
 * @brief Task handles and notification bits.
 * @author papaj-23
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "FreeRTOS.h"
#include "task.h"

#define FRAME_READY   (1UL << 0)
#define DMA_DONE      (1UL << 1)
#define DMA_ERROR     (1UL << 2)
#define BUTTON_EDGE   (1UL << 3)
#define OLED_ENCODER_MOVED (1UL << 4)
#define OLED_IDLE_TIMEOUT  (1UL << 5)

extern TaskHandle_t uiTaskHandle;
extern TaskHandle_t oledTaskHandle;
extern TaskHandle_t debugTaskHandle;
extern TaskHandle_t framTaskHandle;

void Ui_Init(void);
void Fram_Init(void);

#endif
