#include "touch.h"

#include "brightness.h"
#include "cmsis_os.h"
#include "main.h"
#include "my_rtt.h"

static osSemaphoreId_t touchActivationSemaphore;

bool TOUCH_Init(void)
{
	if (touchActivationSemaphore == NULL)
	{
		touchActivationSemaphore = osSemaphoreNew(1U, 0U, NULL);
	}

	return touchActivationSemaphore != NULL;
}

bool TOUCH_Activate(void)
{
	osStatus_t status;

	if (touchActivationSemaphore == NULL)
	{
		return false;
	}

	status = osSemaphoreRelease(touchActivationSemaphore);

	/* A pending activation already guarantees that the task will wake. */
	return (status == osOK) || (status == osErrorResource);
}

void TouchTask_Run(void *argument)
{
	osStatus_t status;
	uint32_t backlightDurationTicks;

	(void)argument;

	if (touchActivationSemaphore == NULL)
	{
		RTT_puts(0, "Touch activation semaphore is not initialized\r\n");
		return;
	}

	backlightDurationTicks =
		BACKLIGHT_ON_DURATION_SEC * osKernelGetTickFreq();

	for (;;)
	{
		status = osSemaphoreAcquire(touchActivationSemaphore, osWaitForever);
		if (status != osOK)
		{
			RTT_printf(0, "Touch activation wait failed: %d\r\n", (int)status);
			continue;
		}

		lcdSetBrightness(getBrightnessPercentsFromLightSensor());

		for (;;)
		{
			status = osSemaphoreAcquire(touchActivationSemaphore,
			                            backlightDurationTicks);
			if (status == osOK)
			{
				continue;
			}
			if (status != osErrorTimeout)
			{
				RTT_printf(0, "Touch duration wait failed: %d\r\n",
				           (int)status);
			}
			break;
		}

		lcdSetBrightness(0U);
	}
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if (GPIO_Pin == TOUCH_INT_Pin)
	{
		(void)TOUCH_Activate();
	}
}
