#include "display.h"
#include "ili9341.h"
#include "brightness.h"

extern TIM_HandleTypeDef htim13;

// Draws the initial template on the display
// Use COLOR_NAVY for dark theme
//
// The header is 20px in height
// Each measurement area is 100px in height (3 areas)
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

  // draw header
	lcdFillRect(0, 0, 239, 20, COLOR_NAVY);

	lcdSetTextFont(&Font16);
	lcdSetCursor(15, 2);
	lcdSetTextColor(COLOR_WHITE, COLOR_NAVY);
	lcdPrintf("DD-MM-YYYY HH:MM:SS");

	// draw temperature measurement area
	lcdSetCursor(2, 22);
	lcdSetTextColor(COLOR_BLACK, COLOR_WHITE);
	lcdPrintf("Temperature 20.24 C");
	lcdFillRect(0, 40, 239, 80, COLOR_NAVY);

	// draw humidity measurement area
	lcdSetCursor(2, 122);
	lcdSetTextColor(COLOR_BLACK, COLOR_WHITE);
	lcdPrintf("Humidity 45.34 %");
	lcdFillRect(0, 140, 239, 80, COLOR_NAVY);

	// draw pressure measurement area
	lcdSetCursor(2, 222);
	lcdSetTextColor(COLOR_BLACK, COLOR_WHITE);
	lcdPrintf("Pressure 890.23 hPa");
	lcdFillRect(0, 240, 239, 80, COLOR_NAVY);

/*	int16_t offset = 0;
	lcdFillRect(0, offset, 240, 10, COLOR_BLUE);
	offset += 10;
	lcdFillRect(0, offset, 240, 10, COLOR_GREEN);
	offset += 10;
	lcdFillRect(0, offset, 240, 10, COLOR_CYAN);
	offset += 10;
	lcdFillRect(0, offset, 240, 10, COLOR_MAGENTA);
	offset += 10;
	lcdFillRect(0, offset, 240, 10, COLOR_NAVY);
	offset += 10;
	lcdFillRect(0, offset, 240, 10, COLOR_DARKGREEN);
	offset += 10;
	lcdFillRect(0, offset, 240, 10, COLOR_DARKCYAN);
	offset += 10;
	lcdFillRect(0, offset, 240, 10, COLOR_MAROON);
	offset += 10;
	lcdFillRect(0, offset, 240, 10, COLOR_PURPLE);
	offset += 10;
	lcdFillRect(0, offset, 240, 10, COLOR_LIGHTGREY);
	offset += 10;
	lcdFillRect(0, offset, 240, 10, COLOR_DARKGREY);
	offset += 10;
	lcdFillRect(0, offset, 240, 10, COLOR_ORANGE);
	offset += 10;
	lcdFillRect(0, offset, 240, 10, COLOR_GREENYELLOW); */

}
