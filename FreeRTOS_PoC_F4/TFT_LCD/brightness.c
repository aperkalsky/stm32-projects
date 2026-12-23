#include "brightness.h"
#include "main.h"
#include "light.h"
#include "my_rtt.h"

#define LCD_PWM_CHANNEL     TIM_CHANNEL_1
#define LCD_BRIGHTNESS_LIGHT_SENSOR_SAMPLES 5U
#define LCD_BRIGHTNESS_PERCENTS_MIN         10U
#define LCD_BRIGHTNESS_PERCENTS_MAX         100U
#define LCD_BRIGHTNESS_CURVE_SEGMENTS       16U

// Approximate gamma 2.2 response, interpolated across the ADC range.
static const uint8_t lightResponseCurve[LCD_BRIGHTNESS_CURVE_SEGMENTS + 1U] = {
	0U, 0U, 1U, 3U, 5U, 8U, 12U, 16U, 22U,
	28U, 36U, 44U, 53U, 63U, 75U, 87U, 100U
};

#ifdef STATIC_BACKLIGHT_CONTROL
#error "If using PWM to control backlight, disable static backlight control"
#endif


extern TIM_HandleTypeDef htim13;

// Set LCD backlight brightness in percents
// NOTE: PWM generation shall be enabled by calling
// HAL_TIM_PWM_Start(&htim13, TIM_CHANNEL_1);
//
void lcdSetBrightness(uint8_t percents)
{
    if (percents > 100)
    {
        percents = 100;
    }

    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim13);

    uint32_t pulse = ((arr + 1U) * percents) / 100U;

    __HAL_TIM_SET_COMPARE(&htim13,
                          LCD_PWM_CHANNEL,
                          pulse);
}

// returns proposed LCD lightness value according to the light sensor
uint8_t getBrightnessPercentsFromLightSensor(void)
{
	uint16_t lightSensorValue;
	HAL_StatusTypeDef status;
	uint32_t curvePosition;
	uint32_t curveIndex;
	uint32_t curveRemainder;
	uint32_t curvedLightPercent;
	uint32_t brightnessRange;

	status = LightSensor_ReadAverage(
		&lightSensorValue, LCD_BRIGHTNESS_LIGHT_SENSOR_SAMPLES);
	if (status != HAL_OK)
	{
		RTT_printf(0, "Light sensor read failed: %d\r\n", (int)status);
		return LCD_BRIGHTNESS_PERCENTS_DEFAULT;
	}

	if (lightSensorValue > LIGHT_SENSOR_ADC_MAX)
	{
		lightSensorValue = LIGHT_SENSOR_ADC_MAX;
	}

	brightnessRange = LCD_BRIGHTNESS_PERCENTS_MAX -
	                  LCD_BRIGHTNESS_PERCENTS_MIN;

	curvePosition = (uint32_t)lightSensorValue *
	                LCD_BRIGHTNESS_CURVE_SEGMENTS;
	curveIndex = curvePosition / LIGHT_SENSOR_ADC_MAX;
	curveRemainder = curvePosition % LIGHT_SENSOR_ADC_MAX;

	if (curveIndex >= LCD_BRIGHTNESS_CURVE_SEGMENTS)
	{
		curvedLightPercent = 100U;
	}
	else
	{
		uint32_t lowerCurveValue = lightResponseCurve[curveIndex];
		uint32_t curveRange =
			lightResponseCurve[curveIndex + 1U] - lowerCurveValue;

		curvedLightPercent = lowerCurveValue +
			((curveRange * curveRemainder) / LIGHT_SENSOR_ADC_MAX);
	}

	return (uint8_t)(LCD_BRIGHTNESS_PERCENTS_MIN +
	                 ((curvedLightPercent * brightnessRange) / 100U));
}
