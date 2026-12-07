#pragma once
#include "usb/usb_host.h"
#ifdef __cplusplus
extern "C" {
#endif
/** Accept devices using their first configuration during host enumeration. */
static inline bool s31UsbSelectFirstConfiguration(const usb_device_desc_t *descriptor, uint8_t *configuration)
{
    (void)descriptor;
    *configuration = 1;
    return true;
}

/** Start USB enumeration tasks. Returns ESP_OK or the failing host error. */
esp_err_t beginUsbMonitor(void);
/** Return the number of successfully enumerated devices since startup. */
unsigned usbDevicesSeen(void);
#ifdef __cplusplus
}
#endif
