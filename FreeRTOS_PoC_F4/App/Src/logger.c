#include "fatfs.h"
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
