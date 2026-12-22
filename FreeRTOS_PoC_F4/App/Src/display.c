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

	lcdSetCursor(2, 30);
	lcdSetTextColor(COLOR_BLACK, COLOR_WHITE);
	lcdPrintf("Temperature 20.24 C");

	lcdSetCursor(2, 120);
	lcdSetTextColor(COLOR_BLACK, COLOR_WHITE);
	lcdPrintf("Humidity 45.34 %");

	lcdSetCursor(2, 220);
	lcdSetTextColor(COLOR_BLACK, COLOR_WHITE);
	lcdPrintf("Pressure 890.23 hPa");

	lcdDrawHLine(0, 240, 318, COLOR_GREEN);
	lcdDrawHLine(0, 240, 290, COLOR_GREEN);
}
