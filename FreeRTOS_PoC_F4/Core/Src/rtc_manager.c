#include "rtc_manager.h"

bool RTCM_IsRTCInitialized(RTC_HandleTypeDef* phrtc)
{
	return (HAL_RTCEx_BKUPRead(phrtc, RTC_INIT_REG) == RTC_INIT_MAGIC);
}
bool RTCM_IsTimeSet(RTC_HandleTypeDef* phrtc)
{
	return (HAL_RTCEx_BKUPRead(phrtc, RTC_VALID_REG) == RTC_TIME_VALID_MAGIC);
}
