#ifndef INC_DISPLAY_H_
#define INC_DISPLAY_H_

#include <stdbool.h>

#include "logger.h"

#define DISPLAY_INPUT_QUEUE_SIZE	5U

void DISPLAY_Init();
bool DISPLAY_QueueInit(void);
bool DISPLAY_QueueMeasurement(const WEATHER_MEASUREMENT* pMeasurement);
void DisplayTask_Run(void *argument);

#endif
