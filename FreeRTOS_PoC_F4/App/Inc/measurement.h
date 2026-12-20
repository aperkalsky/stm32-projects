#ifndef INC_MEASUREMENT_H_
#define INC_MEASUREMENT_H_

#include <stdint.h>

#ifndef MEASUREMENT_PERIOD_SEC
//#define MEASUREMENT_PERIOD_SEC	(5U * 60U)
#define MEASUREMENT_PERIOD_SEC	(5)
#endif

void MeasurementTask_Run(void *argument);

#endif
