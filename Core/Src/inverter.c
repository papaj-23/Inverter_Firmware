/**
 * @file inverter.c
 * @brief Inverter control, precharge, and measurements.
 * @author papaj-23
 */

#include "inverter.h"

#include "adc.h"
#include "scalar_pwm.h"
#include "tim.h"

#include <math.h>

#define PWM_ALLOWED (1UL << 16)
#define RUN_REQUESTED (1UL << 17)
#define OVERCURRENT_TRIP_COUNTS 742 /* 12 A with the nominal current-sense gain. */
#define TWO_PI 6.28318530718f
#define PRECHARGE_ON_MV 305000
#define PRECHARGE_OFF_MV 250000
#define ADC_MV_PER_COUNT (2652.0f / 2048.0f)
#define VDC_MV_PER_COUNT (ADC_MV_PER_COUNT * ((4.0f * 499000.0f + 6200.0f) / 6200.0f))
#define FREQUENCY_RAMP_HZ_PER_SECOND 5.0f
#define CURRENT_RMS_WINDOW_SECONDS 0.2f

typedef enum
{
    PWM_STOPPED,
    PWM_PRIMING,
    PWM_ACTIVE,
} PwmState_t;

typedef struct
{
    uint64_t main;
    uint64_t aux;
    uint64_t neutral;
} CurrentSquares_t;

volatile int32_t inverterPrechargeThresholdMv = PRECHARGE_ON_MV;

static float radiansPerHertz;
static float rampStepHz;
static volatile float rampFrequencyHz;
static float electricalPhase;
static PwmState_t pwmState = PWM_STOPPED;

static volatile uint32_t commandWord = INVERTER_MIN_HZ;
static volatile bool overcurrentTrip;
static volatile bool dcLinkCharged;
static volatile int32_t latestVdcMv;
static volatile uint32_t sampleSequence;
static volatile bool samplesReady;

static uint32_t rmsWindowSamples;
static uint32_t rmsSamplesCollected;
static CurrentSquares_t currentSquares;
static volatile CurrentSquares_t latestCurrentSquares;
static volatile bool currentRmsReady = false;

void DisableDrive(void)
{
    if (__HAL_RCC_GPIOC_IS_CLK_ENABLED())
    {
        HAL_GPIO_WritePin(DRV_DIS_GPIO_Port, DRV_DIS_Pin, GPIO_PIN_SET);
    }
    if (__HAL_RCC_TIM1_IS_CLK_ENABLED())
    {
        CLEAR_BIT(TIM1->BDTR, TIM_BDTR_MOE);
    }
}

void Inverter_StartAcquisition(void)
{
    if (HAL_GPIO_ReadPin(DRV_DIS_GPIO_Port, DRV_DIS_Pin) != GPIO_PIN_SET)
    {
        Error_Handler();
        return;
    }

    DisableDrive();
    uint32_t timerClockHz = HAL_RCC_GetPCLK2Freq();
    const uint32_t ticksPerSample = 2U * htim1.Init.Period * (htim1.Init.Prescaler + 1U);
    const float samplePeriod = (float)ticksPerSample / (float)timerClockHz;
    radiansPerHertz = TWO_PI * samplePeriod;
    rampStepHz = FREQUENCY_RAMP_HZ_PER_SECOND * samplePeriod;
    rmsWindowSamples = (uint32_t)(CURRENT_RMS_WINDOW_SECONDS / samplePeriod + 0.5f);

    /* Enable the six PWM channels while MOE and the gate drivers are off. */
    SET_BIT(TIM1->CCER, TIM_CCER_CC1E | TIM_CCER_CC1NE |
                       TIM_CCER_CC2E | TIM_CCER_CC2NE |
                       TIM_CCER_CC3E | TIM_CCER_CC3NE);

    if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_DIFFERENTIAL_ENDED) != HAL_OK ||
        HAL_ADCEx_InjectedStart_IT(&hadc1) != HAL_OK ||
        HAL_TIM_Base_Start(&htim1) != HAL_OK)
    {
        Error_Handler();
    }
}

InverterState_t Inverter_SetCommand(InverterCommand_t command, const InverterMeasurements_t *measurements)
{
    const uint32_t request = command.frequency_hz | (command.run_requested ? RUN_REQUESTED : 0U);
    /* Publish the decision atomically with respect to the ADC interrupt clearing PWM_ALLOWED. */
    const uint32_t interruptMask = __get_PRIMASK();
    __disable_irq();
    const bool charged = dcLinkCharged;
    const bool pwmWasAllowed = (commandWord & PWM_ALLOWED) != 0U;
    const bool pwmAllowed = measurements != NULL && charged && command.run_requested && !overcurrentTrip &&
                            HAL_GPIO_ReadPin(PRECHARGE_GPIO_Port, PRECHARGE_Pin) == GPIO_PIN_SET;
    commandWord = pwmAllowed ? request | PWM_ALLOWED : request;
    __set_PRIMASK(interruptMask);

    if (pwmAllowed)
    {
        return INVERTER_RUN;
    }
    if (pwmWasAllowed)
    {
        DisableDrive();
    }
    return charged ? INVERTER_STOP : INVERTER_PRECHARGE;
}

bool Inverter_IsRamping(uint16_t targetHz)
{
    return rampFrequencyHz != (float)targetHz;
}

bool Inverter_ReadMeasurements(InverterMeasurements_t *measurements, uint32_t *sequence)
{
    if (!samplesReady)
    {
        return false;
    }

    int32_t vdcMv;
    CurrentSquares_t squares;
    bool rmsReady;
    /* The ISR is the only writer and can preempt this reader. */
    do
    {
        *sequence = sampleSequence;
        vdcMv = latestVdcMv;
        squares = latestCurrentSquares;
        rmsReady = currentRmsReady;
    } while (*sequence != sampleSequence);

    const float amc1200Gain = 8.0f;
    const float shuntOhms = 0.010f;
    *measurements = (InverterMeasurements_t){
        .vdc_mv = vdcMv,
        .current_rms_valid = rmsReady,
    };
    if (rmsReady)
    {
        const float samplesToMean = 1.0f / (float)rmsWindowSamples;
        const float currentMaPerCount = ADC_MV_PER_COUNT / (amc1200Gain * shuntOhms);
        measurements->i_main_ma = (int32_t)(sqrtf((float)squares.main * samplesToMean) * currentMaPerCount);
        measurements->i_aux_ma = (int32_t)(sqrtf((float)squares.aux * samplesToMean) * currentMaPerCount);
        measurements->i_n_ma = (int32_t)(sqrtf((float)squares.neutral * samplesToMean) * currentMaPerCount);
    }
    return true;
}

static uint32_t DutyToCompare(float duty, uint32_t period)
{
    return duty == 1.0f ? period + 1U : (uint32_t)(duty * (float)period + 0.5f);
}

static void ControlStepFromISR(uint16_t frequencyHz, bool pwmAllowed)
{
    if (!pwmAllowed)
    {
        if (pwmState != PWM_STOPPED)
        {
            electricalPhase = 0.0f;
            rampFrequencyHz = 0.0f;
            pwmState = PWM_STOPPED;
        }
        return;
    }

    const float targetHz = (float)frequencyHz;
    float nextHz = rampFrequencyHz;
    const float differenceHz = targetHz - nextHz;
    if (differenceHz > rampStepHz)
    {
        nextHz += rampStepHz;
    }
    else if (differenceHz < -rampStepHz)
    {
        nextHz -= rampStepHz;
    }
    else
    {
        nextHz = targetHz;
    }

    rampFrequencyHz = nextHz;
    const ScalarPwmDuty_t duty = ScalarPwm_VfDuty(nextHz, electricalPhase);
    const uint32_t period = TIM1->ARR;

    /* Write all three preloads before the next timer update. CH4 triggers ADC1. */
    TIM1->CCR1 = DutyToCompare(duty.d, period);
    TIM1->CCR2 = DutyToCompare(duty.q, period);
    TIM1->CCR3 = DutyToCompare(duty.n, period);

    if (pwmState == PWM_PRIMING)
    {
        /* The first set of compare values has transferred from preload. */
        __HAL_TIM_MOE_ENABLE(&htim1);
        HAL_GPIO_WritePin(DRV_DIS_GPIO_Port, DRV_DIS_Pin, GPIO_PIN_RESET);
        pwmState = PWM_ACTIVE;
    }
    else if (pwmState == PWM_STOPPED)
    {
        pwmState = PWM_PRIMING;
    }

    electricalPhase += radiansPerHertz * nextHz;
    if (electricalPhase >= TWO_PI)
    {
        electricalPhase -= TWO_PI;
    }
}

void Inverter_OnSamplesFromISR(const InverterSamples_t *samples)
{
    const uint32_t request = commandWord;
    const bool overcurrent =
        samples->i_main <= -OVERCURRENT_TRIP_COUNTS || samples->i_main >= OVERCURRENT_TRIP_COUNTS ||
        samples->i_aux <= -OVERCURRENT_TRIP_COUNTS || samples->i_aux >= OVERCURRENT_TRIP_COUNTS ||
        samples->i_n <= -OVERCURRENT_TRIP_COUNTS || samples->i_n >= OVERCURRENT_TRIP_COUNTS;
    if (overcurrent)
    {
        if (!overcurrentTrip)
        {
            overcurrentTrip = true;
            DisableDrive();
        }
    }
    else if ((request & RUN_REQUESTED) == 0U)
    {
        overcurrentTrip = false;
    }

    const int32_t vdcMv = (int32_t)(samples->vdc * VDC_MV_PER_COUNT);
    const bool charged = vdcMv > PRECHARGE_OFF_MV &&
                         (dcLinkCharged || vdcMv >= inverterPrechargeThresholdMv);
    if (charged != dcLinkCharged)
    {
        if (!charged)
        {
            commandWord &= ~PWM_ALLOWED;
            DisableDrive();
        }
        HAL_GPIO_WritePin(PRECHARGE_GPIO_Port, PRECHARGE_Pin, charged ? GPIO_PIN_SET : GPIO_PIN_RESET);
        dcLinkCharged = charged;
    }

    ControlStepFromISR((uint16_t)request, charged && !overcurrentTrip && (request & PWM_ALLOWED) != 0U);

    currentSquares.main += (int32_t)samples->i_main * samples->i_main;
    currentSquares.aux += (int32_t)samples->i_aux * samples->i_aux;
    currentSquares.neutral += (int32_t)samples->i_n * samples->i_n;
    if (++rmsSamplesCollected == rmsWindowSamples)
    {
        latestCurrentSquares = currentSquares;
        currentSquares = (CurrentSquares_t){0};
        rmsSamplesCollected = 0;
        currentRmsReady = true;
    }

    latestVdcMv = vdcMv;
    ++sampleSequence;
    samplesReady = true;
}
