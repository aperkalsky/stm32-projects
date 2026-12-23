#include "fatfs.h"
#include "ff.h"
#include "cmsis_os.h"
#include "logger.h"
#include "my_rtt.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define LOG_MAX_MONTHLY_LOG_FILES	256U
#define LOG_WRITE_ALLOCATION_RESERVE_CLUSTERS	2U

static uint8_t loggerInitialized;
static osMessageQueueId_t loggerInputQueue;
static osSemaphoreId_t loggerInputSemaphore;

LogStatus_t LOG_QueueInit(void)
{
	if (loggerInputQueue == NULL)
	{
		loggerInputQueue = osMessageQueueNew(LOG_INPUT_QUEUE_SIZE,
		                                     (uint32_t)sizeof(WEATHER_MEASUREMENT),
		                                     NULL);
		if (loggerInputQueue == NULL)
		{
			return LOG_ERROR;
		}
	}
	if (loggerInputSemaphore == NULL)
	{
		loggerInputSemaphore = osSemaphoreNew(LOG_INPUT_QUEUE_SIZE, 0U, NULL);
		if (loggerInputSemaphore == NULL)
		{
			return LOG_ERROR;
		}
	}

	return LOG_OK;
}

LogStatus_t LOG_Init(void)
{
	FRESULT result;

	if (LOG_QueueInit() != LOG_OK)
	{
		return LOG_ERROR;
	}

	if (loggerInitialized)
	{
		return LOG_OK;
	}

	result = f_mount(&SDFatFS, (const TCHAR *)SDPath, 1);
	if (result != FR_OK)
	{
		return (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
	}

	loggerInitialized = 1U;
	return LOG_OK;
}

LogStatus_t LOG_CreateTestFile(void)
{
	static const char message[] = "Hello world";
	FRESULT result;
	UINT bytesWritten;
	LogStatus_t status = LOG_OK;

	if (!loggerInitialized)
	{
		return LOG_ERROR;
	}

	result = f_open(&SDFile, "/test.txt", FA_CREATE_ALWAYS | FA_WRITE);
	if (result != FR_OK)
	{
		return (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
	}

	result = f_write(&SDFile, message, sizeof(message) - 1U, &bytesWritten);
	if (result != FR_OK)
	{
		status = (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
	}
	else if (bytesWritten != sizeof(message) - 1U)
	{
		status = LOG_ERROR;
	}

	result = f_close(&SDFile);
	if ((status == LOG_OK) && (result != FR_OK))
	{
		status = (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
	}

	return status;
}

static LogStatus_t LOG_GetSpaceUsage(uint64_t* pFreeBytes,
                                     uint64_t* pUsedBytes,
                                     uint64_t* pClusterSizeBytes)
{
	FRESULT result;
	DWORD freeClusters;
	FATFS *fileSystem;
	uint32_t sectorSize;
	DWORD totalClusters;
	uint64_t clusterSizeBytes;

	if ((pFreeBytes == NULL) && (pUsedBytes == NULL) &&
	    (pClusterSizeBytes == NULL))
	{
		return LOG_INVALID_ARGUMENT;
	}
	if (!loggerInitialized)
	{
		return LOG_ERROR;
	}

	result = f_getfree((const TCHAR *)SDPath, &freeClusters, &fileSystem);
	if (result != FR_OK)
	{
		return (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
	}
	if (fileSystem == NULL)
	{
		return LOG_ERROR;
	}
	if (fileSystem->n_fatent < 2U)
	{
		return LOG_ERROR;
	}

	totalClusters = fileSystem->n_fatent - 2U;
	if (freeClusters > totalClusters)
	{
		return LOG_ERROR;
	}

#if _MAX_SS == _MIN_SS
	sectorSize = _MIN_SS;
#else
	sectorSize = fileSystem->ssize;
#endif

	clusterSizeBytes = (uint64_t)fileSystem->csize * sectorSize;
	if (pFreeBytes != NULL)
	{
		*pFreeBytes = (uint64_t)freeClusters * clusterSizeBytes;
	}
	if (pUsedBytes != NULL)
	{
		*pUsedBytes = (uint64_t)(totalClusters - freeClusters) * clusterSizeBytes;
	}
	if (pClusterSizeBytes != NULL)
	{
		*pClusterSizeBytes = clusterSizeBytes;
	}

	return LOG_OK;
}

LogStatus_t LOG_ReportFreeSpace(uint32_t* pBytes)
{
	LogStatus_t status;
	uint64_t freeBytes;
	uint32_t freeSpaceMiB;

	if (pBytes == NULL)
	{
		return LOG_INVALID_ARGUMENT;
	}

	status = LOG_GetSpaceUsage(&freeBytes, NULL, NULL);
	if (status != LOG_OK)
	{
		return status;
	}

	freeSpaceMiB = (uint32_t)(freeBytes / (1024ULL * 1024ULL));
	RTT_printf(0, "SD free space: %lu MiB\r\n", (unsigned long)freeSpaceMiB);

	*pBytes = (uint32_t)freeBytes;

	return LOG_OK;
}

LogStatus_t LOG_ReportUsedSpace(uint32_t* pBytes)
{
	LogStatus_t status;
	uint64_t usedBytes;
	uint32_t usedSpaceMiB;

	if (pBytes == NULL)
	{
		return LOG_INVALID_ARGUMENT;
	}

	status = LOG_GetSpaceUsage(NULL, &usedBytes, NULL);
	if (status != LOG_OK)
	{
		return status;
	}

	usedSpaceMiB = (uint32_t)(usedBytes / (1024ULL * 1024ULL));
	RTT_printf(0, "SD used space: %lu MiB\r\n", (unsigned long)usedSpaceMiB);

	*pBytes = (uint32_t)usedBytes;

	return LOG_OK;
}

LogStatus_t LOG_GetNumFiles(uint16_t* pNum)
{
	DIR directory;
	FILINFO entry;
	FRESULT result;
	LogStatus_t status = LOG_OK;
	uint16_t fileCount = 0;

	if (pNum == NULL)
	{
		return LOG_INVALID_ARGUMENT;
	}
	if (!loggerInitialized)
	{
		return LOG_ERROR;
	}

	result = f_opendir(&directory, "/");
	if (result != FR_OK)
	{
		return (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
	}

	for (;;)
	{
		result = f_readdir(&directory, &entry);
		if (result != FR_OK)
		{
			status = (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
			break;
		}
		if (entry.fname[0] == '\0')
		{
			break;
		}
		if ((entry.fattrib & AM_DIR) == 0U)
		{
			++fileCount;
		}
	}

	result = f_closedir(&directory);
	if ((status == LOG_OK) && (result != FR_OK))
	{
		status = (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
	}
	if (status == LOG_OK)
	{
		*pNum = fileCount;
	}

	return status;
}

LogStatus_t LOG_GetFileInfo(uint8_t fileIndex, FILE_INFO* pInfo)
{
	DIR directory;
	FILINFO entry;
	FRESULT result;
	LogStatus_t status = LOG_OK;
	uint16_t currentFileIndex = 0;
	uint32_t nameLength;
	uint8_t found = 0;

	if (pInfo == NULL)
	{
		return LOG_INVALID_ARGUMENT;
	}
	if (!loggerInitialized)
	{
		return LOG_ERROR;
	}

	result = f_opendir(&directory, "/");
	if (result != FR_OK)
	{
		return (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
	}

	for (;;)
	{
		result = f_readdir(&directory, &entry);
		if (result != FR_OK)
		{
			status = (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
			break;
		}
		if (entry.fname[0] == '\0')
		{
			break;
		}
		if ((entry.fattrib & AM_DIR) != 0U)
		{
			continue;
		}
		if (currentFileIndex == fileIndex)
		{
			nameLength = 0;
			while ((nameLength < sizeof(pInfo->fileName) - 1U) &&
			       (entry.fname[nameLength] != '\0'))
			{
				pInfo->fileName[nameLength] = entry.fname[nameLength];
				++nameLength;
			}
			pInfo->fileName[nameLength] = '\0';
			pInfo->fileSize = (uint32_t)entry.fsize;
			found = 1U;
			break;
		}

		++currentFileIndex;
	}

	result = f_closedir(&directory);
	if ((status == LOG_OK) && (result != FR_OK))
	{
		status = (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
	}
	if (status != LOG_OK)
	{
		if (found)
		{
			pInfo->fileName[0] = '\0';
			pInfo->fileSize = 0U;
		}
		return status;
	}
	if (!found)
	{
		return LOG_INVALID_ARGUMENT;
	}

	return LOG_OK;
}

static LogStatus_t LOG_MapFatFsResult(FRESULT result)
{
	return (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
}

LogStatus_t LOG_QueueMeasurement(const WEATHER_MEASUREMENT* pMeasurement)
{
	osStatus_t result;

	if (pMeasurement == NULL)
	{
		return LOG_INVALID_ARGUMENT;
	}
	if ((loggerInputQueue == NULL) || (loggerInputSemaphore == NULL))
	{
		return LOG_ERROR;
	}

	result = osMessageQueuePut(loggerInputQueue, pMeasurement, 0U, 0U);
	if (result != osOK)
	{
		return ((result == osErrorResource) || (result == osErrorTimeout))
			? LOG_TIMEOUT : LOG_ERROR;
	}

	result = osSemaphoreRelease(loggerInputSemaphore);
	if (result != osOK)
	{
		RTT_printf(0, "Logger semaphore release failed: %d\r\n", (int)result);
		return LOG_ERROR;
	}

	return LOG_OK;
}

static uint8_t LOG_DecodeBcd(uint8_t bcdValue, uint8_t maxValue, uint8_t* pValue)
{
	uint8_t highDigit = (uint8_t)(bcdValue >> 4);
	uint8_t lowDigit = (uint8_t)(bcdValue & 0x0FU);

	if ((highDigit > 9U) || (lowDigit > 9U))
	{
		return 0U;
	}

	*pValue = (uint8_t)(highDigit * 10U + lowDigit);
	return (*pValue <= maxValue) ? 1U : 0U;
}

static uint8_t LOG_ValidateTimestamp(const WEATHER_MEASUREMENT* pMeasurement,
                                    uint16_t* pYear,
                                    uint8_t* pMonth,
                                    uint8_t* pDate,
                                    uint8_t* pHours,
                                    uint8_t* pMinutes,
                                    uint8_t* pSeconds)
{
	uint8_t year;
	uint8_t daysInMonth;
	uint16_t fullYear;

	if (!LOG_DecodeBcd(pMeasurement->year, 99U, &year) ||
	    !LOG_DecodeBcd(pMeasurement->month, 12U, pMonth) ||
	    !LOG_DecodeBcd(pMeasurement->date, 31U, pDate) ||
	    !LOG_DecodeBcd(pMeasurement->hours, 23U, pHours) ||
	    !LOG_DecodeBcd(pMeasurement->minutes, 59U, pMinutes) ||
	    !LOG_DecodeBcd(pMeasurement->seconds, 59U, pSeconds) ||
	    (*pMonth == 0U) || (*pDate == 0U))
	{
		return 0U;
	}

	fullYear = (uint16_t)(2000U + year);
	switch (*pMonth)
	{
	case 2U:
		daysInMonth = 28U;
		if (((fullYear % 4U) == 0U) &&
		    (((fullYear % 100U) != 0U) || ((fullYear % 400U) == 0U)))
		{
			daysInMonth = 29U;
		}
		break;
	case 4U:
	case 6U:
	case 9U:
	case 11U:
		daysInMonth = 30U;
		break;
	default:
		daysInMonth = 31U;
		break;
	}

	if (*pDate > daysInMonth)
	{
		return 0U;
	}

	*pYear = fullYear;
	return 1U;
}

static uint8_t LOG_BuildMonthlyPath(uint16_t year,
                                    uint8_t month,
                                    char* pPath,
                                    size_t pathSize)
{
	int written = snprintf(pPath, pathSize, "/%04u_%02u.log",
	                       (unsigned int)year, (unsigned int)month);

	return ((written >= 0) && ((size_t)written < pathSize)) ? 1U : 0U;
}

static uint8_t LOG_ParseMonthlyLogName(const TCHAR* pName,
                                       uint16_t* pYear,
                                       uint8_t* pMonth)
{
	static const char expectedExtension[] = "log";
	uint16_t year = 0U;
	uint8_t month;
	uint8_t index;
	char extensionCharacter;

	if ((pName[0] == '\0') || (pName[11] != '\0') || (pName[4] != '_') ||
	    (pName[7] != '.'))
	{
		return 0U;
	}

	for (index = 0U; index < 4U; ++index)
	{
		if ((pName[index] < '0') || (pName[index] > '9'))
		{
			return 0U;
		}
		year = (uint16_t)(year * 10U + (uint16_t)(pName[index] - '0'));
	}

	if ((pName[5] < '0') || (pName[5] > '9') ||
	    (pName[6] < '0') || (pName[6] > '9'))
	{
		return 0U;
	}
	month = (uint8_t)((pName[5] - '0') * 10U + (pName[6] - '0'));
	if ((month < 1U) || (month > 12U))
	{
		return 0U;
	}

	for (index = 0U; index < 3U; ++index)
	{
		extensionCharacter = pName[8U + index];
		if ((extensionCharacter >= 'A') && (extensionCharacter <= 'Z'))
		{
			extensionCharacter = (char)(extensionCharacter + ('a' - 'A'));
		}
		if (extensionCharacter != expectedExtension[index])
		{
			return 0U;
		}
	}

	*pYear = year;
	*pMonth = month;
	return 1U;
}

static void LOG_CopyFileName(char* pDestination, const TCHAR* pSource)
{
	uint32_t index = 0U;

	while ((index < (FILE_NAME_8_3_BUF_SIZE - 1U)) && (pSource[index] != '\0'))
	{
		pDestination[index] = pSource[index];
		++index;
	}
	pDestination[index] = '\0';
}

static LogStatus_t LOG_DeleteOldestMonthlyLog(uint16_t targetYear, uint8_t targetMonth)
{
	DIR directory;
	FILINFO entry;
	FRESULT result;
	LogStatus_t status = LOG_OK;
	uint8_t found = 0U;
	uint16_t candidateYear;
	uint8_t candidateMonth;
	uint32_t candidateOrder;
	uint32_t oldestOrder = 0xFFFFFFFFUL;
	char oldestName[FILE_NAME_8_3_BUF_SIZE];
	char path[FILE_NAME_8_3_BUF_SIZE + 1U];
	int written;

	result = f_opendir(&directory, "/");
	if (result != FR_OK)
	{
		return LOG_MapFatFsResult(result);
	}

	for (;;)
	{
		result = f_readdir(&directory, &entry);
		if (result != FR_OK)
		{
			status = LOG_MapFatFsResult(result);
			break;
		}
		if (entry.fname[0] == '\0')
		{
			break;
		}
		if (((entry.fattrib & AM_DIR) != 0U) ||
		    !LOG_ParseMonthlyLogName(entry.fname, &candidateYear, &candidateMonth) ||
		    ((candidateYear == targetYear) && (candidateMonth == targetMonth)))
		{
			continue;
		}

		candidateOrder = (uint32_t)candidateYear * 12U + candidateMonth;
		if ((!found) || (candidateOrder < oldestOrder))
		{
			LOG_CopyFileName(oldestName, entry.fname);
			oldestOrder = candidateOrder;
			found = 1U;
		}
	}

	result = f_closedir(&directory);
	if ((status == LOG_OK) && (result != FR_OK))
	{
		status = LOG_MapFatFsResult(result);
	}
	if (status != LOG_OK)
	{
		return status;
	}
	if (!found)
	{
		return LOG_ERROR;
	}

	written = snprintf(path, sizeof(path), "/%s", oldestName);
	if ((written < 0) || ((size_t)written >= sizeof(path)))
	{
		return LOG_ERROR;
	}

	result = f_unlink((const TCHAR *)path);
	return (result == FR_OK) ? LOG_OK : LOG_MapFatFsResult(result);
}

static LogStatus_t LOG_EnsureFreeSpace(uint16_t targetYear, uint8_t targetMonth)
{
	uint16_t deletedFiles = 0U;
	uint64_t freeBytes;
	uint64_t clusterSizeBytes;
	uint64_t requiredFreeBytes;
	LogStatus_t status;

	for (;;)
	{
		status = LOG_GetSpaceUsage(&freeBytes, NULL, &clusterSizeBytes);
		if (status != LOG_OK)
		{
			return status;
		}

		/* Preserve the configured reserve after a possible file and directory cluster allocation. */
		requiredFreeBytes = (uint64_t)LOG_MIN_FREE_SPACE_ON_CARD +
		                    (LOG_WRITE_ALLOCATION_RESERVE_CLUSTERS * clusterSizeBytes);
		if (freeBytes >= requiredFreeBytes)
		{
			return LOG_OK;
		}
		if (deletedFiles >= LOG_MAX_MONTHLY_LOG_FILES)
		{
			return LOG_ERROR;
		}

		status = LOG_DeleteOldestMonthlyLog(targetYear, targetMonth);
		if (status != LOG_OK)
		{
			return status;
		}
		++deletedFiles;
	}
}

static LogStatus_t LOG_WriteEntry(const char* pPath,
                                 uint16_t year,
                                 uint8_t month,
                                 const LOG_ENTRY* pEntry)
{
	FIL file;
	FRESULT result;
	FRESULT rollbackResult;
	FRESULT closeResult;
	FSIZE_t originalSize;
	UINT bytesWritten = 0U;
	LogStatus_t status;

	status = LOG_EnsureFreeSpace(year, month);
	if (status != LOG_OK)
	{
		return status;
	}

	result = f_open(&file, (const TCHAR *)pPath, FA_OPEN_APPEND | FA_WRITE);
	if (result != FR_OK)
	{
		return LOG_MapFatFsResult(result);
	}

	originalSize = f_size(&file);
	result = f_write(&file, pEntry, (UINT)sizeof(*pEntry), &bytesWritten);
	if ((result == FR_OK) && (bytesWritten == sizeof(*pEntry)))
	{
		result = f_close(&file);
		return (result == FR_OK) ? LOG_OK : LOG_MapFatFsResult(result);
	}

	rollbackResult = f_lseek(&file, originalSize);
	if (rollbackResult == FR_OK)
	{
		rollbackResult = f_truncate(&file);
	}
	closeResult = f_close(&file);
	if ((rollbackResult != FR_OK) || (closeResult != FR_OK))
	{
		return LOG_ERROR;
	}

	return (result == FR_OK) ? LOG_ERROR : LOG_MapFatFsResult(result);
}

LogStatus_t LOG_SaveMeasurement(WEATHER_MEASUREMENT* pMeasurement)
{
	LOG_ENTRY entry;
	uint16_t year;
	uint8_t month;
	char path[FILE_NAME_8_3_BUF_SIZE + 1U];

	if (pMeasurement == NULL)
	{
		return LOG_INVALID_ARGUMENT;
	}
	if (!loggerInitialized)
	{
		return LOG_ERROR;
	}
	if (!LOG_ValidateTimestamp(pMeasurement, &year, &month, &entry.date,
	                           &entry.hours, &entry.minutes, &entry.seconds))
	{
		return LOG_INVALID_ARGUMENT;
	}
	if (!LOG_BuildMonthlyPath(year, month, path, sizeof(path)))
	{
		return LOG_ERROR;
	}

	entry.temperature_x100 = pMeasurement->temperature_x100;
	entry.humidity_x100 = pMeasurement->humidity_x100;
	entry.pressure_x100 = pMeasurement->pressure_x100;

	return LOG_WriteEntry(path, year, month, &entry);
}

static uint8_t LOG_IsValidRootFileName(const char* pFileName)
{
	uint32_t length = 0U;

	if (pFileName == NULL)
	{
		return 0U;
	}

	while ((length < FILE_NAME_8_3_BUF_SIZE) && (pFileName[length] != '\0'))
	{
		if ((pFileName[length] == '/') || (pFileName[length] == '\\') ||
		    (pFileName[length] == ':'))
		{
			return 0U;
		}
		++length;
	}

	if (((length == 1U) && (pFileName[0] == '.')) ||
	    ((length == 2U) && (pFileName[0] == '.') && (pFileName[1] == '.')))
	{
		return 0U;
	}

	return ((length > 0U) && (length < FILE_NAME_8_3_BUF_SIZE)) ? 1U : 0U;
}

LogStatus_t LOG_ReadFile(char* fileName, uint8_t* pData, uint32_t offset, uint16_t size)
{
	FIL file;
	FRESULT result;
	FRESULT closeResult;
	UINT bytesRead = 0U;
	LogStatus_t status = LOG_OK;
	char path[FILE_NAME_8_3_BUF_SIZE + 1U];
	int written;

	if (!LOG_IsValidRootFileName(fileName) || (pData == NULL))
	{
		return LOG_INVALID_ARGUMENT;
	}
	if (!loggerInitialized)
	{
		return LOG_ERROR;
	}

	written = snprintf(path, sizeof(path), "/%s", fileName);
	if ((written < 0) || ((size_t)written >= sizeof(path)))
	{
		return LOG_INVALID_ARGUMENT;
	}

	result = f_open(&file, (const TCHAR *)path, FA_READ);
	if (result != FR_OK)
	{
		return LOG_MapFatFsResult(result);
	}

	result = f_lseek(&file, (FSIZE_t)offset);
	if (result != FR_OK)
	{
		status = LOG_MapFatFsResult(result);
	}
	else
	{
		result = f_read(&file, pData, (UINT)size, &bytesRead);
		if (result != FR_OK)
		{
			RTT_printf(0, "FatFs f_read failed: result=%d, requested=%u, read=%u\r\n",
			           (int)result, (unsigned int)size, (unsigned int)bytesRead);
			status = LOG_MapFatFsResult(result);
		}
		else if (bytesRead != size)
		{
			RTT_printf(0, "FatFs f_read short read: requested=%u, read=%u\r\n",
			           (unsigned int)size, (unsigned int)bytesRead);
			status = LOG_ERROR;
		}
	}

	closeResult = f_close(&file);
	if ((status == LOG_OK) && (closeResult != FR_OK))
	{
		status = LOG_MapFatFsResult(closeResult);
	}

	return status;
}

void LoggerTask_Run(void *argument)
{
	WEATHER_MEASUREMENT measurement;
	LogStatus_t status;
	osStatus_t queueStatus;

	(void)argument;

	for (;;)
	{
		status = LOG_Init();
		if (status == LOG_OK)
		{
			break;
		}

		RTT_printf(0, "Logger initialization failed: %d\r\n", (int)status);
		(void)osDelay(osKernelGetTickFreq());
	}

	for (;;)
	{
		queueStatus = osSemaphoreAcquire(loggerInputSemaphore, osWaitForever);
		if (queueStatus != osOK)
		{
			RTT_printf(0, "Logger semaphore wait failed: %d\r\n", (int)queueStatus);
			(void)osDelay(1U);
			continue;
		}

		queueStatus = osMessageQueueGet(loggerInputQueue, &measurement, NULL, 0U);
		if (queueStatus != osOK)
		{
			RTT_printf(0, "Logger queue read failed: %d\r\n", (int)queueStatus);
			continue;
		}

		status = LOG_SaveMeasurement(&measurement);
		if (status != LOG_OK)
		{
			RTT_printf(0, "Measurement logging failed: %d\r\n", (int)status);
		}
	}
}
