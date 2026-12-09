/**
 * @file oled.h
 * @brief OLED display API.
 * @author papaj-23
 */

#ifndef OLED_H
#define OLED_H

#include "inverter.h"

void Oled_Init(void);
bool Oled_AcceptInput(void);
bool Oled_PublishFrame(uint16_t frequencyHz, const char *status,
                       const InverterMeasurements_t *measurements);

#endif
