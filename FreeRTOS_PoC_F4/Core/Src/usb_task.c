#include "usb_task.h"
#include "cmsis_os.h"
#include "my_rtt.h"
#include "protocol.h"
#include "main.h"
#include "debug_io.h"


static volatile bool usbConfigured = false;
static AppMode_t appMode = APP_MODE_UNDEFINED;

void App_USB_SetConfigured(bool configured)
{
	usbConfigured = configured;
}

AppMode_t App_GetMode(void)
{
	return appMode;
}

AppMode_t App_DetectMode(uint32_t timeout_ms)
{
	uint32_t start = HAL_GetTick();

	appMode = APP_MODE_UNDEFINED;

	while ((HAL_GetTick() - start) < timeout_ms)
	{
		if (usbConfigured)
		{
			appMode = APP_MODE_SERVICE;
			return appMode;
		}
		 HAL_Delay(100);
	}

	appMode = APP_MODE_NORMAL;
	return appMode;
}

void UsbTask_Run(void *argument)
{
	//	TickType_t lastWakeTime = xTaskGetTickCount();

	/* Infinite loop */
	for(;;)
	{
		//		static int8_t CDC_Receive_FS(uint8_t* Buf, uint32_t *Len)
		//		RTT_puts(0, "In USB task\r\n");
		Protocol_Process();
		osDelay(1);
		//	  vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(1000));
	}
}
