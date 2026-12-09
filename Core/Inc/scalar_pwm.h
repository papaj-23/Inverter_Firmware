/**
 * @file scalar_pwm.h
 * @brief Scalar PWM modulation API.
 * @author papaj-23
 */

#ifndef SCALAR_PWM_H
#define SCALAR_PWM_H

typedef struct
{
    float d;
    float q;
    float n;
} ScalarPwmDuty_t;

/* References are winding voltages normalized to the DC-link voltage. */
ScalarPwmDuty_t ScalarPwm_Modulate(float d, float q);

/* Scalar V/f with quadrature winding references. */
ScalarPwmDuty_t ScalarPwm_VfDuty(float frequencyHz, float phaseRadians);

#endif
