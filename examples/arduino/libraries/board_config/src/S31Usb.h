#pragma once
#include "usb/usb_host.h"
#ifdef __cplusplus
extern "C" {
#endif
/** Install the USB host with the board's enumeration support. Returns the host driver status. */
esp_err_t s31UsbHostInstall(const usb_host_config_t *config);

/** Accept devices using their first configuration during host enumeration. */
static inline bool s31UsbSelectFirstConfiguration(const usb_device_desc_t *descriptor, uint8_t *configuration)
{
    (void)descriptor;
    *configuration = 1;
    return true;
}

/** Start USB enumeration tasks. Returns ESP_OK or the failing host error. */
esp_err_t beginUsbMonitor(void);
/** Optional notification from the USB client task. The descriptor is valid only during the call. */
typedef void (*s31_usb_event_callback_t)(bool connected, esp_err_t status,
                                         const usb_device_desc_t *descriptor, const char *speed);
/** Start enumeration and report hotplug events to the application. */
esp_err_t beginUsbMonitorWithCallback(s31_usb_event_callback_t callback);
/** Return the number of successfully enumerated devices since startup. */
unsigned usbDevicesSeen(void);
#ifdef __cplusplus
}
#endif
