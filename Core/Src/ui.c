/**
 * @file ui.c
 * @brief User input and UI task.
 * @author papaj-23
 */

#include "app_tasks.h"
#include "debug_uart.h"
#include "inverter.h"
#include "oled.h"
#include "tim.h"

#define UI_POLL_MS             10
#define BUTTON_DEBOUNCE_MS     100
#define MEASUREMENT_REFRESH_MS 1000
#define MEASUREMENT_TIMEOUT_MS (2 * UI_POLL_MS)
#define STATUS_LED_RISE_MS     500
#define STATUS_LED_FALL_MS     500
#define STATUS_LED_LEVEL_MAX   255U
#define ENCODER_DIRECTION      (-1)
#define UI_STACK_WORDS         512

TaskHandle_t uiTaskHandle;
static StaticTask_t uiTaskStorage;
static StackType_t uiTaskStack[UI_STACK_WORDS];

typedef enum
{
    STATUS_LED_OFF = 0,
    STATUS_LED_ON,
    STATUS_LED_PULSE,
} StatusLedMode_t;

static const char *const stateLabel[] = {
    [INVERTER_STOP] = "STOP",
    [INVERTER_PRECHARGE] = "PRECHARGE",
    [INVERTER_RUN] = "RUN",
};

static const char *const stateLog[] = {
    [INVERTER_STOP] = "UI STOP\r\n",
    [INVERTER_PRECHARGE] = "UI PRECHARGE\r\n",
    [INVERTER_RUN] = "UI RUN\r\n",
};

static const StatusLedMode_t stateLedMode[] = {
    [INVERTER_STOP] = STATUS_LED_OFF,
    [INVERTER_PRECHARGE] = STATUS_LED_PULSE,
    [INVERTER_RUN] = STATUS_LED_ON,
};

static bool PollEncoderButton(TickType_t now, TickType_t *lastPressAt)
{
    uint32_t events;
    if (xTaskNotifyWait(0U, BUTTON_EDGE, &events, 0U) != pdTRUE ||
        (events & BUTTON_EDGE) == 0U ||
        now - *lastPressAt < pdMS_TO_TICKS(BUTTON_DEBOUNCE_MS))
    {
        return false;
    }

    *lastPressAt = now;
    return Oled_AcceptInput();
}

static uint16_t PollEncoder(uint16_t frequencyHz, uint16_t *lastEncoder)
{
    const uint16_t encoder = (uint16_t)__HAL_TIM_GET_COUNTER(&htim3);
    const int16_t delta = (int16_t)(uint16_t)(encoder - *lastEncoder);
    *lastEncoder = encoder;
    if (delta == 0 || !Oled_AcceptInput())
    {
        return frequencyHz;
    }

    /* TIM3 uses x1 encoder mode. */
    const int nextFrequency = (int)frequencyHz + ENCODER_DIRECTION * delta;
    if (nextFrequency < INVERTER_MIN_HZ)
    {
        return INVERTER_MIN_HZ;
    }
    if (nextFrequency > INVERTER_MAX_HZ)
    {
        return INVERTER_MAX_HZ;
    }
    return (uint16_t)nextFrequency;
}

static void UpdateStatusLed(StatusLedMode_t nextMode, TickType_t now)
{
    static StatusLedMode_t mode = STATUS_LED_OFF;
    static TickType_t modeSince;
    const TickType_t rise = pdMS_TO_TICKS(STATUS_LED_RISE_MS);

    if (nextMode != mode)
    {
        modeSince = nextMode == STATUS_LED_PULSE && mode == STATUS_LED_ON ? now - rise : now;
        mode = nextMode;
    }

    uint32_t level = mode == STATUS_LED_ON ? STATUS_LED_LEVEL_MAX : 0U;
    if (mode == STATUS_LED_PULSE)
    {
        const TickType_t fall = pdMS_TO_TICKS(STATUS_LED_FALL_MS);
        const TickType_t phase = (now - modeSince) % (rise + fall);
        level = phase < rise ? STATUS_LED_LEVEL_MAX * phase / rise :
                               STATUS_LED_LEVEL_MAX * (rise + fall - phase) / fall;
    }

    const uint32_t period = __HAL_TIM_GET_AUTORELOAD(&htim16);
    const uint32_t compare = period * level * level / (STATUS_LED_LEVEL_MAX * STATUS_LED_LEVEL_MAX);
    __HAL_TIM_SET_COMPARE(&htim16, TIM_CHANNEL_1, compare);
}

static void UiTask(void *argument)
{
    (void)argument;
    TickType_t wakeTime = xTaskGetTickCount();
    TickType_t lastDisplayUpdate = wakeTime - pdMS_TO_TICKS(MEASUREMENT_REFRESH_MS);
    TickType_t lastButtonPressAt = wakeTime;
    __HAL_GPIO_EXTI_CLEAR_IT(ENC_BTN_Pin);

    uint16_t lastEncoder = (uint16_t)__HAL_TIM_GET_COUNTER(&htim3);
    InverterCommand_t command = {
        .frequency_hz = INVERTER_DEFAULT_HZ,
        .run_requested = false
    };
    InverterState_t state = Inverter_SetCommand(command, NULL);
    InverterMeasurements_t measurements = {0};
    InverterMeasurements_t displayedMeasurements = {0};
    const InverterMeasurements_t *displayedReadings = NULL;
    uint32_t lastSampleSequence = 0;
    TickType_t lastSampleAt = wakeTime;
    bool haveSample = false;
    bool frameProcessing = false;
    Debug_Write(stateLog[state]);

    for (;;)
    {
        const TickType_t now = xTaskGetTickCount();
        const uint16_t frequency = PollEncoder(command.frequency_hz, &lastEncoder);
        const bool pressed = PollEncoderButton(now, &lastButtonPressAt);
        frameProcessing = frameProcessing && !pressed && frequency == command.frequency_hz;
        command.frequency_hz = frequency;
        command.run_requested ^= pressed;

        uint32_t sequence;
        if (Inverter_ReadMeasurements(&measurements, &sequence) &&
            (!haveSample || sequence != lastSampleSequence))
        {
            haveSample = true;
            lastSampleSequence = sequence;
            lastSampleAt = now;
        }
        const bool fresh = haveSample && now - lastSampleAt < pdMS_TO_TICKS(MEASUREMENT_TIMEOUT_MS);
        const InverterMeasurements_t *readings = fresh ? &measurements : NULL;
        const InverterState_t nextState = Inverter_SetCommand(command, readings);
        if (nextState != state)
        {
            state = nextState;
            Debug_Write(stateLog[state]);
            frameProcessing = false;
        }

        const StatusLedMode_t ledMode = state == INVERTER_RUN && Inverter_IsRamping(frequency) ?
                                        STATUS_LED_PULSE : stateLedMode[state];
        UpdateStatusLed(ledMode, now);

        if (now - lastDisplayUpdate >= pdMS_TO_TICKS(MEASUREMENT_REFRESH_MS))
        {
            lastDisplayUpdate = now;
            displayedReadings = NULL;
            if (readings != NULL)
            {
                displayedMeasurements = *readings;
                displayedReadings = &displayedMeasurements;
            }
            frameProcessing = false;
        }
        if (!frameProcessing)
        {
            frameProcessing = Oled_PublishFrame(command.frequency_hz, stateLabel[state], displayedReadings);
        }

        xTaskDelayUntil(&wakeTime, pdMS_TO_TICKS(UI_POLL_MS));
    }
}

void Ui_Init(void)
{
    uiTaskHandle = xTaskCreateStatic(UiTask, "ui", UI_STACK_WORDS, NULL,
                                     tskIDLE_PRIORITY + 3U, uiTaskStack, &uiTaskStorage);
    if (uiTaskHandle == NULL)
    {
        Error_Handler();
    }
}
