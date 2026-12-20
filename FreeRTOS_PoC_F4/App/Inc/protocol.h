#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include "flash.h"
#include "logger.h"
#include "tlv_common.h"

#define RX_RING_SIZE           1024 // ring buffer for collecting Rx packets

#define SD_FILE_READ_BUF_SIZE  256


// buffers to send/receive data from/to USB stack
// ----------------------------------------------

// here we collect incoming TLV bytes of Rx packet
#define RX_RAW_PACKET_BUF_SIZE (TLV_RX_HEADER_SIZE + TLV_MAX_RX_PAYLOAD_SIZE + TLV_RX_FOOTER_SIZE)

// here we prepare formatted TLV response
#define TX_RAW_PACKET_BUF_SIZE (TLV_TX_HEADER_SIZE + TLV_MAX_TX_PAYLOAD_SIZE + TLV_TX_FOOTER_SIZE)

// The buffer size for CRC calculation is in 4-byte words. We need to relate its size to the size
// of TX buffer payload (it's longer than Rx) plus header size. Add extra word to compensate the
// division remainder
#define CRC_CALC_BUF_SIZE (((TLV_MAX_TX_PAYLOAD_SIZE + TLV_TX_HEADER_SIZE) / 4) + 1)
#define USB_TX_BUSY_WAIT_TIMEOUT_MS  100

// Data structures

#pragma pack(push, 1)

typedef struct{
	uint8_t major;
	uint8_t minor;
} GET_FW_VERSION_OUT;

typedef struct{
	uint32_t id;
} GET_FLASH_ID_OUT;

typedef struct{
	uint32_t address;
	uint16_t size;	// because we can read up to 256 bytes (0x100)
} READ_FLASH_IN;

typedef struct{
	uint8_t data[FLASH_PAGE_SIZE];
} READ_FLASH_OUT;

typedef struct{
	uint32_t address;
	uint16_t size;	// because we can read up to 256 bytes (0x100)
	uint8_t data[FLASH_PAGE_SIZE];
} WRITE_FLASH_IN;

typedef struct
{
	float temperature;
	float humidity;
	float pressure;
} GET_WEATHER_OUT;

typedef struct
{
	uint32_t freeBytes;
	uint32_t usedBytes;
	uint16_t numFiles;
} SD_CARD_INFO_OUT;

typedef struct
{
	uint8_t fileIndex;
} SD_FILE_INFO_IN;

typedef struct
{
	char fileName[FILE_NAME_8_3_BUF_SIZE];
	uint32_t fileSize;
} SD_FILE_INFO_OUT;

typedef struct
{
	char fileName[FILE_NAME_8_3_BUF_SIZE];
	uint32_t offset;
	uint16_t numBytes;
} SD_FILE_DATA_IN;

typedef struct
{
	uint8_t data[SD_FILE_READ_BUF_SIZE];
} SD_FILE_DATA_OUT;

typedef struct{
  uint8_t Hours;            /*!< Specifies the RTC Time Hour.
                                 This parameter must be a number between Min_Data = 0 and Max_Data = 12 if the RTC_HourFormat_12 is selected
                                 This parameter must be a number between Min_Data = 0 and Max_Data = 23 if the RTC_HourFormat_24 is selected */

  uint8_t Minutes;          /*!< Specifies the RTC Time Minutes.
                                 This parameter must be a number between Min_Data = 0 and Max_Data = 59 */

  uint8_t Seconds;          /*!< Specifies the RTC Time Seconds.
                                 This parameter must be a number between Min_Data = 0 and Max_Data = 59 */

  uint8_t TimeFormat;       /*!< Specifies the RTC AM/PM Time.
                                 This parameter can be a value of @ref RTC_AM_PM_Definitions */

  uint8_t Month;    /*!< Specifies the RTC Date Month (in BCD format).
                         This parameter can be a value of @ref RTC_Month_Date_Definitions */

  uint8_t Date;     /*!< Specifies the RTC Date.
                         This parameter must be a number between Min_Data = 1 and Max_Data = 31 */

  uint8_t Year;     /*!< Specifies the RTC Date Year.
                         This parameter must be a number between Min_Data = 0 and Max_Data = 99 */
} DATE_TIME_IN_OUT;


#pragma pack(pop)

// buffer sizes depend on the commands
#define TLV_MAX_RX_PAYLOAD_SIZE (sizeof(WRITE_FLASH_IN))	// fit Flash page buffer size
#define TLV_MAX_TX_PAYLOAD_SIZE (sizeof(READ_FLASH_OUT))

// exported functions
void Protocol_Process(void);

#endif
