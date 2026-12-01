#ifndef USB_TASK_H
#define USB_TASK_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    APP_MODE_UNDEFINED = 0,
    APP_MODE_NORMAL,
    APP_MODE_SERVICE
} AppMode_t;

/* Called by the USB CDC middleware. */
void App_USB_SetConfigured(bool configured);

/* Returns the mode selected at startup. */
AppMode_t App_DetectMode(uint32_t timeout_ms);

AppMode_t App_GetMode(void);

void UsbTask_Run(void *argument);

#endif
