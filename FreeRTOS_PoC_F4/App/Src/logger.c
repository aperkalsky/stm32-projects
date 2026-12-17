#include "fatfs.h"
#include "ff.h"
#include "logger.h"
#include "my_rtt.h"

#include <stdint.h>

static uint8_t loggerInitialized;

LogStatus_t LOG_Init(void)
{
	FRESULT result;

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

LogStatus_t LOG_ReportFreeSpace(uint32_t* pBytes)
{
	FRESULT result;
	DWORD freeClusters;
	FATFS *fileSystem;
	uint32_t sectorSize;
	uint64_t freeBytes;
	uint32_t freeSpaceMiB;

	if (pBytes == NULL)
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

#if _MAX_SS == _MIN_SS
	sectorSize = _MIN_SS;
#else
	sectorSize = fileSystem->ssize;
#endif

	freeBytes = (uint64_t)freeClusters * fileSystem->csize * sectorSize;
	freeSpaceMiB = (uint32_t)(freeBytes / (1024ULL * 1024ULL));
	RTT_printf(0, "SD free space: %lu MiB\r\n", (unsigned long)freeSpaceMiB);

	*pBytes = (uint32_t)freeBytes;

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
