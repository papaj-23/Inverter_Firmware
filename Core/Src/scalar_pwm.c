/**
 * @file scalar_pwm.c
 * @brief Scalar V/f control and PWM modulation.
 * @author papaj-23
 */

#include "scalar_pwm.h"

#include <math.h>

#define AUX_VOLTAGE_SCALE 1.06f

static float SaturateDuty(float duty)
{
    if (duty < 0.0f)
    {
        return 0.0f;
    }
    if (duty > 1.0f)
    {
        return 1.0f;
    }
    return duty;
}

ScalarPwmDuty_t ScalarPwm_Modulate(float d, float q)
{
    const float minimum = d < q ? d : q;
    const float maximum = d > q ? d : q;
    const float vmin = minimum < 0.0f ? minimum : 0.0f;
    const float vmax = maximum > 0.0f ? maximum : 0.0f;
    const float commonMode = -0.5f * (vmax + vmin);

    return (ScalarPwmDuty_t){
        .d = SaturateDuty((d + commonMode) + 0.5f),
        .q = SaturateDuty((q + commonMode) + 0.5f),
        .n = SaturateDuty(0.5f + commonMode),
    };
}

ScalarPwmDuty_t ScalarPwm_VfDuty(float frequencyHz, float phaseRadians)
{
    const float baseFrequencyHz = 50.0f;
    const float maxAmplitude = 0.70710678118f; /* 1/sqrt(2) */
    /* With quadrature references, the peak MAIN-to-AUX span must fit within VDC. */
    const float modulationLimit =
        1.0f / (maxAmplitude * sqrtf(1.0f + AUX_VOLTAGE_SCALE * AUX_VOLTAGE_SCALE));
    const float maxVoltageRatio = modulationLimit < 1.0f ? modulationLimit : 1.0f;
    float voltageRatio = frequencyHz / baseFrequencyHz;
    if (voltageRatio < 0.02f)
    {
        voltageRatio = 0.02f;
    }
    else if (voltageRatio > maxVoltageRatio)
    {
        voltageRatio = maxVoltageRatio;
    }

    const float amplitude = maxAmplitude * voltageRatio;
    return ScalarPwm_Modulate(amplitude * sinf(phaseRadians),
                              AUX_VOLTAGE_SCALE * amplitude * cosf(phaseRadians));
}
