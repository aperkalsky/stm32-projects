#include "display.h"
#include "ili9341.h"

void DISPLAY_Init()
{
  lcdInit();
  lcdBacklightOn();
  lcdFillRGB(COLOR_WHITE);
}
