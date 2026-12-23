#ifndef LIGHT_SENSOR_H
#define LIGHT_SENSOR_H

#include "main.h"
#include <stdint.h>

#define LIGHT_SENSOR_ADC_MAX       4095U
#define LIGHT_SENSOR_VDDA_MV       3300U
#define LIGHT_SENSOR_DEFAULT_SAMPLES 16U

HAL_StatusTypeDef LightSensor_Init(void);

HAL_StatusTypeDef LightSensor_ReadRaw(uint16_t *value);

HAL_StatusTypeDef LightSensor_ReadAverage(uint16_t *value, uint8_t samples);

uint32_t LightSensor_GetVoltageMv(uint16_t adcValue);

#endif
