#include "display.h"
#include "ili9341.h"
#include "brightness.h"

extern TIM_HandleTypeDef htim13;

void DISPLAY_Init()
{
	// start PWM for backlight brightness control
  HAL_TIM_PWM_Start(&htim13, TIM_CHANNEL_1);

  lcdInit();

#ifdef STATIC_BACKLIGHT_CONTROL
  // if backlight control is connected to PB15 (on/off)
  lcdBacklightOn();
#else
  // if backlight control is connected to PA6 (PWM control)
  lcdSetBrightness(20);
#endif

  lcdFillRGB(COLOR_WHITE);

	lcdSetTextFont(&Font16);
	lcdSetCursor(14, 2);
	lcdSetTextColor(COLOR_BLACK, COLOR_WHITE);
	lcdPrintf("DD-MM-YYYY HH:MM:SS");

}
