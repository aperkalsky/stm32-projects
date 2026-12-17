#ifndef INC_LOGGER_H_
#define INC_LOGGER_H_

// Return statuses
typedef enum{
	LOG_OK = 0,
	LOG_TIMEOUT,
	LOG_INVALID_ARGUMENT,
	LOG_ERROR
}LogStatus_t;

LogStatus_t LOG_CreateTestFile(void);
LogStatus_t LOG_ReportFreeSpace(uint32_t* pBytes);

#endif
