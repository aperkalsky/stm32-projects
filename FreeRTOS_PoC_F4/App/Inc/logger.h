#ifndef INC_LOGGER_H_
#define INC_LOGGER_H_

#include <stdint.h>
#include "measurement.h"

#define FILE_NAME_8_3_BUF_SIZE	14
#define LOG_INPUT_QUEUE_SIZE	5U
#define LOG_MIN_FREE_SPACE_ON_CARD	(512U * 5U)
#ifndef LOG_QUEUE_POLLING_PERIOD_SEC
#define LOG_QUEUE_POLLING_PERIOD_SEC	MEASUREMENT_PERIOD_SEC
#endif

// Return statuses
typedef enum{
	LOG_OK = 0,
	LOG_TIMEOUT,
	LOG_INVALID_ARGUMENT,
	LOG_ERROR
}LogStatus_t;

typedef struct
{
	char fileName[FILE_NAME_8_3_BUF_SIZE];
	uint32_t fileSize;
} FILE_INFO;

#pragma pack(push, 1)

typedef struct
{
	/* RTC date/time fields are BCD; year 00-99 maps to 2000-2099. */
	uint8_t year;
	uint8_t month;
	uint8_t date;
	uint8_t hours;
	uint8_t minutes;
	uint8_t seconds;
	uint32_t temperature_x100;
	uint32_t humidity_x100;
	uint32_t pressure_x100;
}WEATHER_MEASUREMENT;

typedef struct
{
	/* On-card date/time fields are decimal; year/month are in the filename. */
	uint8_t date;
	uint8_t hours;
	uint8_t minutes;
	uint8_t seconds;
	uint32_t temperature_x100;
	uint32_t humidity_x100;
	uint32_t pressure_x100;
}LOG_ENTRY;

#pragma pack(pop)

LogStatus_t LOG_Init(void);
LogStatus_t LOG_QueueInit(void);
LogStatus_t LOG_CreateTestFile(void);
LogStatus_t LOG_ReportFreeSpace(uint32_t* pBytes);
LogStatus_t LOG_ReportUsedSpace(uint32_t* pBytes);
LogStatus_t LOG_GetNumFiles(uint16_t* pNum);
/* fileIndex is zero-based in FatFs directory iteration order. */
LogStatus_t LOG_GetFileInfo(uint8_t fileIndex, FILE_INFO* pInfo);
/* Nonblocking producer API; returns LOG_TIMEOUT when the queue is full. */
LogStatus_t LOG_QueueMeasurement(const WEATHER_MEASUREMENT* pMeasurement);
/* Writes one dequeued measurement to its YYYY_MM.log file. */
LogStatus_t LOG_SaveMeasurement(WEATHER_MEASUREMENT* pMeasurement);
/* Reads exactly size bytes from a root-directory file starting at offset. */
LogStatus_t LOG_ReadFile(char* fileName, uint8_t* pData, uint32_t offset, uint16_t size);
void LoggerTask_Run(void *argument);

#endif
