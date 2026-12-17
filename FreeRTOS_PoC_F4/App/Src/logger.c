#include "fatfs.h"
#include "logger.h"

LogStatus_t LOG_CreateTestFile(void)
{
	static const char message[] = "Hello world";
	FRESULT result;
	UINT bytesWritten;
	LogStatus_t status = LOG_OK;

	result = f_mount(&SDFatFS, (const TCHAR *)SDPath, 1);
	if (result != FR_OK)
	{
		return (result == FR_TIMEOUT) ? LOG_TIMEOUT : LOG_ERROR;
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
