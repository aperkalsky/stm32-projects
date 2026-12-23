#include "display.h"
#include "ili9341.h"
#include "brightness.h"
#include "cmsis_os.h"
#include "my_rtt.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define MAX_CHARS_IN_LCD_LINE	21U

extern TIM_HandleTypeDef htim13;

static osMessageQueueId_t displayMeasurementQueue;
static osSemaphoreId_t displayMeasurementSemaphore;

static void DISPLAY_OnNewMeasurement(WEATHER_MEASUREMENT* pMeasurement);
static void DISPLAY_PrintTimestamp(WEATHER_MEASUREMENT* pMeasurement);
static void DISPLAY_PrintTemperature(WEATHER_MEASUREMENT* pMeasurement);
static void DISPLAY_PrintHumidity(WEATHER_MEASUREMENT* pMeasurement);
static void DISPLAY_PrintPressure(WEATHER_MEASUREMENT* pMeasurement);

// Draws the initial template on the display
// Use COLOR_NAVY for dark theme
//
// The header is 20px in height
// Each measurement area is 100px in height (3 areas)
void DISPLAY_Init()
{
	WEATHER_MEASUREMENT emptyMeasurement = {0};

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
	lcdSetTextFont(&Font16);

  // draw header
	lcdFillRect(0, 0, 239, 20, COLOR_NAVY);
	DISPLAY_PrintTimestamp(&emptyMeasurement);

	// draw temperature measurement area
	lcdFillRect(0, 40, 239, 80, COLOR_NAVY);
	DISPLAY_PrintTemperature(&emptyMeasurement);

	// draw humidity measurement area
	lcdFillRect(0, 140, 239, 80, COLOR_NAVY);
	DISPLAY_PrintHumidity(&emptyMeasurement);

	// draw pressure measurement area
	lcdFillRect(0, 240, 239, 80, COLOR_NAVY);
	DISPLAY_PrintPressure(&emptyMeasurement);
}

bool DISPLAY_QueueInit(void)
{
	if (displayMeasurementQueue == NULL)
	{
		displayMeasurementQueue = osMessageQueueNew(
			DISPLAY_INPUT_QUEUE_SIZE, (uint32_t)sizeof(WEATHER_MEASUREMENT), NULL);
	}
	if (displayMeasurementSemaphore == NULL)
	{
		displayMeasurementSemaphore = osSemaphoreNew(DISPLAY_INPUT_QUEUE_SIZE, 0U, NULL);
	}

	return (displayMeasurementQueue != NULL) &&
	       (displayMeasurementSemaphore != NULL);
}

bool DISPLAY_QueueMeasurement(const WEATHER_MEASUREMENT* pMeasurement)
{
	if ((pMeasurement == NULL) || (displayMeasurementQueue == NULL) ||
	    (displayMeasurementSemaphore == NULL))
	{
		return false;
	}

	if (osMessageQueuePut(displayMeasurementQueue, pMeasurement, 0U, 0U) != osOK)
	{
		return false;
	}
	if (osSemaphoreRelease(displayMeasurementSemaphore) != osOK)
	{
		RTT_puts(0, "Display measurement semaphore release failed\r\n");
		return false;
	}

	return true;
}

void DisplayTask_Run(void *argument)
{
	WEATHER_MEASUREMENT measurement;
	osStatus_t status;

	(void)argument;
	if ((displayMeasurementQueue == NULL) ||
	    (displayMeasurementSemaphore == NULL))
	{
		RTT_puts(0, "Display task queues are not initialized\r\n");
		return;
	}

	for (;;)
	{
		status = osSemaphoreAcquire(displayMeasurementSemaphore, osWaitForever);
		if (status != osOK)
		{
			RTT_printf(0, "Display semaphore wait failed: %d\r\n", (int)status);
			(void)osDelay(1U);
			continue;
		}

		status = osMessageQueueGet(displayMeasurementQueue, &measurement, NULL, 0U);
		if (status != osOK)
		{
			RTT_printf(0, "Display measurement queue read failed: %d\r\n",
			           (int)status);
			continue;
		}

		DISPLAY_OnNewMeasurement(&measurement);
	}
}

static void DISPLAY_OnNewMeasurement(WEATHER_MEASUREMENT* pMeasurement)
{
	// update text
	DISPLAY_PrintTimestamp(pMeasurement);
	DISPLAY_PrintTemperature(pMeasurement);
	DISPLAY_PrintHumidity(pMeasurement);
	DISPLAY_PrintPressure(pMeasurement);

	// TODO: update graphs
}

static uint8_t DISPLAY_DecodeBcd(uint8_t value)
{
	return (uint8_t)(((value >> 4) * 10U) + (value & 0x0FU));
}

static void DISPLAY_PrintFormattedText(char* text, int length)
{
	static const char outOfRange[] = "Out of range";
	int index;

	if ((length < 0) || (length > (int)MAX_CHARS_IN_LCD_LINE))
	{
		memcpy(text, outOfRange, sizeof(outOfRange));
		length = (int)(sizeof(outOfRange) - 1U);
	}

	for (index = length; index < (int)MAX_CHARS_IN_LCD_LINE; ++index)
	{
		text[index] = ' ';
	}
	text[MAX_CHARS_IN_LCD_LINE] = '\0';
	lcdPrintf("%s", text);
}

static void DISPLAY_PrintTimestamp(WEATHER_MEASUREMENT* pMeasurement)
{
	char text[MAX_CHARS_IN_LCD_LINE + 1U];
	uint8_t year = DISPLAY_DecodeBcd(pMeasurement->year);
	uint8_t month = DISPLAY_DecodeBcd(pMeasurement->month);
	uint8_t date = DISPLAY_DecodeBcd(pMeasurement->date);
	uint8_t hours = DISPLAY_DecodeBcd(pMeasurement->hours);
	uint8_t minutes = DISPLAY_DecodeBcd(pMeasurement->minutes);
	uint8_t seconds = DISPLAY_DecodeBcd(pMeasurement->seconds);
	uint16_t fullYear = (uint16_t)(2000U + year);
	int length;

	length = snprintf(text, sizeof(text), "%02u-%02u-%04u %02u:%02u:%02u",
	                  (unsigned int)date, (unsigned int)month,
	                  (unsigned int)fullYear, (unsigned int)hours,
	                  (unsigned int)minutes, (unsigned int)seconds);

	lcdSetCursor(15, 2);
	lcdSetTextColor(COLOR_WHITE, COLOR_NAVY);
	DISPLAY_PrintFormattedText(text, length);
}

static void DISPLAY_PrintTemperature(WEATHER_MEASUREMENT* pMeasurement)
{
	char text[MAX_CHARS_IN_LCD_LINE + 1U];
	uint32_t value = pMeasurement->temperature_x100;
	int length;

	length = snprintf(text, sizeof(text), "Temperature %lu.%02lu C",
	                  (unsigned long)(value / 100U),
	                  (unsigned long)(value % 100U));

	lcdSetCursor(2, 22);
	lcdSetTextColor(COLOR_BLACK, COLOR_WHITE);
	DISPLAY_PrintFormattedText(text, length);
}

static void DISPLAY_PrintHumidity(WEATHER_MEASUREMENT* pMeasurement)
{
	char text[MAX_CHARS_IN_LCD_LINE + 1U];
	uint32_t value = pMeasurement->humidity_x100;
	int length;

	length = snprintf(text, sizeof(text), "Humidity %lu.%02lu %%",
	                  (unsigned long)(value / 100U),
	                  (unsigned long)(value % 100U));

	lcdSetCursor(2, 122);
	lcdSetTextColor(COLOR_BLACK, COLOR_WHITE);
	DISPLAY_PrintFormattedText(text, length);
}

static void DISPLAY_PrintPressure(WEATHER_MEASUREMENT* pMeasurement)
{
	char text[MAX_CHARS_IN_LCD_LINE + 1U];
	uint32_t value = pMeasurement->pressure_x100;
	int length;

	length = snprintf(text, sizeof(text), "Pressure %lu.%02lu hPa",
	                  (unsigned long)(value / 100U),
	                  (unsigned long)(value % 100U));

	lcdSetCursor(2, 222);
	lcdSetTextColor(COLOR_BLACK, COLOR_WHITE);
	DISPLAY_PrintFormattedText(text, length);
}
