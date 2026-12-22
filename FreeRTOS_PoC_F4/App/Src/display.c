#include "display.h"
#include "ili9341.h"
#include "brightness.h"

extern TIM_HandleTypeDef htim13;

void DISPLAY_Init()
{
	// start PWM for backlight brightness control
  HAL_TIM_PWM_Start(&htim13, TIM_CHANNEL_1);

  lcdInit();

  // if backlight control is connected to PB15 (on/off)
  lcdBacklightOn();

  // if backlight control is connected to PA6 (PWM control)
  lcdSetBrightness(50);

  lcdFillRGB(COLOR_WHITE);
}
