#ifndef INC_TOUCH_H_
#define INC_TOUCH_H_

#include <stdbool.h>

#define BACKLIGHT_ON_DURATION_SEC 30U

bool TOUCH_Init(void);
bool TOUCH_Activate(void);
void TouchTask_Run(void *argument);

#endif
