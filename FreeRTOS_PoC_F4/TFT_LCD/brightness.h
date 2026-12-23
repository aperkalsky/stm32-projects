#ifndef BRIGHTNESS_H_
#define BRIGHTNESS_H_

#include <stdint.h>

#define LCD_BRIGHTNESS_PERCENTS_DEFAULT 20U

void lcdSetBrightness(uint8_t percents);
uint8_t getBrightnessPercentsFromLightSensor(void);

#endif
