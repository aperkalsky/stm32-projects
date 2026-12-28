#ifndef INC_MEASUREMENT_H_
#define INC_MEASUREMENT_H_

#include <stdint.h>

#ifndef MEASUREMENT_PERIOD_SEC
#define MEASUREMENT_PERIOD_SEC	(6U * 60U)	// every 6 min
//#define MEASUREMENT_PERIOD_SEC	5U
#endif

void MeasurementTask_Run(void *argument);

#endif
