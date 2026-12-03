#ifndef INC_RTC_MANAGER_H_
#define INC_RTC_MANAGER_H_

#include "main.h"
#include <stdbool.h>

#define RTC_INIT_MAGIC       0x57454154U
#define RTC_TIME_VALID_MAGIC 0x54494D45U

#define RTC_INIT_REG         RTC_BKP_DR0
#define RTC_VALID_REG        RTC_BKP_DR1

bool RTCM_IsRTCInitialized(RTC_HandleTypeDef* phrtc);
bool RTCM_IsTimeSet(RTC_HandleTypeDef* phrtc);

#endif
