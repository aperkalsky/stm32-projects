#include "measurement.h"

#include "cmsis_os.h"
#include "debug_io.h"
#include "display.h"
#include "logger.h"
#include "main.h"
#include "my_rtt.h"
#include "usb_task.h"
#include "weather.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

extern RTC_HandleTypeDef hrtc;

static bool Measurement_ConvertToX100(float value, uint32_t* pValue)
{
	double scaledValue = (double)value * 100.0;

	if ((pValue == NULL) || !(scaledValue >= 0.0) ||
	    (scaledValue > (double)UINT32_MAX))
	{
		return false;
	}

	*pValue = (uint32_t)scaledValue;
	return true;
}

static bool Measurement_ReadTimestamp(WEATHER_MEASUREMENT* pMeasurement)
{
	RTC_TimeTypeDef time = {0};
	RTC_DateTypeDef date = {0};

	if ((HAL_RTC_GetTime(&hrtc, &time, RTC_FORMAT_BCD) != HAL_OK) ||
	    (HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BCD) != HAL_OK))
	{
//		RTT_puts(0, "Measurement: RTC read failed\r\n");
		return false;
	}

	pMeasurement->year = date.Year;
	pMeasurement->month = date.Month;
	pMeasurement->date = date.Date;
	pMeasurement->hours = time.Hours;
	pMeasurement->minutes = time.Minutes;
	pMeasurement->seconds = time.Seconds;
	return true;
}

static void Measurement_CaptureAndQueue(void)
{
	WEATHER_MEASUREMENT measurement = {0};
	float temperature = 0.0f;
	float humidity = 0.0f;
	float pressure = 0.0f;
	bool temperatureHumidityOk;
	bool pressureOk;
	LogStatus_t logStatus;
	bool displayQueued;

	if (!Measurement_ReadTimestamp(&measurement))
	{
		return;
	}

	temperatureHumidityOk =
		WEATHER_GetTemperatureAndHumidity(&temperature, &humidity);
	pressureOk = WEATHER_GetPressure(&pressure);

	if (temperatureHumidityOk)
	{
		if (temperature < 0.0f)
		{
			RTT_puts(0, "Measurement: negative temperature stored as zero\r\n");
		}
		else if (!Measurement_ConvertToX100(temperature,
		                                   &measurement.temperature_x100))
		{
			RTT_puts(0, "Measurement: invalid temperature stored as zero\r\n");
		}

		if (!Measurement_ConvertToX100(humidity, &measurement.humidity_x100))
		{
			RTT_puts(0, "Measurement: invalid humidity stored as zero\r\n");
		}
	}
	else
	{
		RTT_puts(0, "Measurement: temperature/humidity read failed\r\n");
	}

	if (pressureOk)
	{
		if (!Measurement_ConvertToX100(pressure, &measurement.pressure_x100))
		{
			RTT_puts(0, "Measurement: invalid pressure stored as zero\r\n");
		}
	}
	else
	{
		RTT_puts(0, "Measurement: pressure read failed\r\n");
	}

	logStatus = LOG_QueueMeasurement(&measurement);
	if (logStatus != LOG_OK)
	{
		RTT_printf(0, "Measurement: queue insert failed: %d\r\n", (int)logStatus);
	}

	displayQueued = DISPLAY_QueueMeasurement(&measurement);
	if (!displayQueued)
	{
		RTT_puts(0, "Measurement: display queue insert failed\r\n");
	}
}

static AppMode_t Measurement_DetectUsbMode(void)
{
	AppMode_t usbMode = App_DetectMode(5000U);

	switch (usbMode)
	{
	case APP_MODE_NORMAL:
		DBG0_High();
		break;

	case APP_MODE_SERVICE:
		DBG1_High();
		break;

	default:
		break;
	}

#if defined(DEBUG) && defined(ENABLE_RTT_LOGGING)
	SEGGER_RTT_printf(0, "USB mode = %d\r\n", (int)usbMode);
#endif

	return usbMode;
}

void MeasurementTask_Run(void *argument)
{
	AppMode_t usbMode;
	uint32_t periodTicks;
	uint32_t nextWakeTime;
	uint32_t tickFrequency;
	uint64_t periodTicksWide;

	(void)argument;
	usbMode = Measurement_DetectUsbMode();

	if (usbMode != APP_MODE_NORMAL)
	{
		for (;;)
		{
			(void)osDelay(osKernelGetTickFreq());
		}
	}

	tickFrequency = osKernelGetTickFreq();
	periodTicksWide = (uint64_t)MEASUREMENT_PERIOD_SEC * tickFrequency;
	if ((tickFrequency == 0U) || (MEASUREMENT_PERIOD_SEC == 0U) ||
	    (periodTicksWide > 0x7FFFFFFFU))
	{
		RTT_puts(0, "Measurement: invalid measurement period\r\n");
		for (;;)
		{
			(void)osDelay((tickFrequency != 0U) ? tickFrequency : 1U);
		}
	}
	periodTicks = (uint32_t)periodTicksWide;

	nextWakeTime = osKernelGetTickCount();
	for (;;)
	{
		Measurement_CaptureAndQueue();
		nextWakeTime += periodTicks;
		if (osDelayUntil(nextWakeTime) != osOK)
		{
			RTT_puts(0, "Measurement: periodic delay failed\r\n");
			(void)osDelay(tickFrequency);
			nextWakeTime = osKernelGetTickCount();
		}
	}
}
