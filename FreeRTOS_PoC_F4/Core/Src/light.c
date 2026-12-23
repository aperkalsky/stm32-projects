#include "light.h"

extern ADC_HandleTypeDef hadc3;

HAL_StatusTypeDef LightSensor_Init(void)
{
	return HAL_ADC_Start(&hadc3) == HAL_OK
			? HAL_ADC_Stop(&hadc3)
					: HAL_ERROR;
}

HAL_StatusTypeDef LightSensor_ReadRaw(uint16_t *value)
{
	HAL_StatusTypeDef status;

	if (value == NULL)
		return HAL_ERROR;

	status = HAL_ADC_Start(&hadc3);

	if (status != HAL_OK)
		return status;

	status = HAL_ADC_PollForConversion(&hadc3, 10);

	if (status == HAL_OK)
	{
		*value = (uint16_t)HAL_ADC_GetValue(&hadc3);
	}

	HAL_ADC_Stop(&hadc3);

	return status;
}

HAL_StatusTypeDef LightSensor_ReadAverage(
		uint16_t *value,
		uint8_t samples)
{
	uint32_t sum = 0;
	uint16_t sample;

	if ((value == NULL) || (samples == 0))
		return HAL_ERROR;

	for (uint8_t i = 0; i < samples; i++)
	{
		HAL_StatusTypeDef status =
				LightSensor_ReadRaw(&sample);

		if (status != HAL_OK)
			return status;

		sum += sample;
	}

	*value = (uint16_t)(sum / samples);

	return HAL_OK;
}

uint32_t LightSensor_GetVoltageMv(uint16_t adcValue)
{
	return ((uint32_t)adcValue * LIGHT_SENSOR_VDDA_MV)
			/ LIGHT_SENSOR_ADC_MAX;
}
