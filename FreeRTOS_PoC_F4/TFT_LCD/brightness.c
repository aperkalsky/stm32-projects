#include "brightness.h"
#include "main.h"

#define LCD_PWM_CHANNEL     TIM_CHANNEL_1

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
uint8_t getBrightnessPercentsFromLightSensor()
{
	return 0;
}
