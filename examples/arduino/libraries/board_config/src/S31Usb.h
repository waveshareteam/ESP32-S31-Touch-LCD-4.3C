#pragma once
#include "esp_err.h"
#ifdef __cplusplus
extern "C" {
#endif
/** Start USB enumeration tasks. Returns ESP_OK or the failing host error. */
esp_err_t beginUsbMonitor(void);
/** Return the number of successfully enumerated devices since startup. */
unsigned usbDevicesSeen(void);
#ifdef __cplusplus
}
#endif
