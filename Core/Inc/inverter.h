/**
 * @file inverter.h
 * @brief Inverter control and measurements API.
 * @author papaj-23
 */

#ifndef INVERTER_H
#define INVERTER_H

#include <stdbool.h>
#include <stdint.h>

#define INVERTER_MIN_HZ 2
#define INVERTER_DEFAULT_HZ 10
#define INVERTER_MAX_HZ 50

extern volatile int32_t inverterPrechargeThresholdMv;

typedef struct
{
    uint16_t frequency_hz;
    bool run_requested;
} InverterCommand_t;

typedef enum
{
    INVERTER_STOP,
    INVERTER_PRECHARGE,
    INVERTER_RUN,
} InverterState_t;

/* Calibrated ADC counts centred on the differential ADC midpoint (0x800). */
typedef struct
{
    int16_t vdc;
    int16_t i_main;
    int16_t i_aux;
    int16_t i_n;
} InverterSamples_t;

typedef struct
{
    int32_t vdc_mv;
    int32_t i_main_ma;
    int32_t i_aux_ma;
    int32_t i_n_ma;
    bool current_rms_valid;
} InverterMeasurements_t;

void Inverter_StartAcquisition(void);
void DisableDrive(void);
InverterState_t Inverter_SetCommand(InverterCommand_t command, const InverterMeasurements_t *measurements);
bool Inverter_IsRamping(uint16_t targetHz);
bool Inverter_ReadMeasurements(InverterMeasurements_t *measurements, uint32_t *sequence);
void Inverter_OnSamplesFromISR(const InverterSamples_t *samples);

#endif
