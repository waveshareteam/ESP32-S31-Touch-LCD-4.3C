#include <stdio.h>
#include "esp_arduino_version.h"
#include "sdkconfig.h"
#include "S31Usb.h"

// 3 KiB covers the IDF camera example's 3000 bytes in whole 64-byte EP0 packets.
#define S31_ENUM_DESCRIPTOR_BYTES 3072

#if CONFIG_IDF_TARGET_ESP32S31 && ESP_ARDUINO_VERSION == ESP_ARDUINO_VERSION_VAL(4, 0, 0) && \
    CONFIG_USB_HOST_CONTROL_TRANSFER_MAX_SIZE < S31_ENUM_DESCRIPTOR_BYTES
// Rebuild only the enumeration unit from the USB component shipped with this core.
// Its descriptor check and its control URB allocation use the same setting.
// Upstream: espressif/esp-usb, host/usb/src/enum.c at 7d9431146f9078ebe4f0ac94e9a69e88cee64deb.
#undef CONFIG_USB_HOST_CONTROL_TRANSFER_MAX_SIZE
#define CONFIG_USB_HOST_CONTROL_TRANSFER_MAX_SIZE S31_ENUM_DESCRIPTOR_BYTES
#include "vendor/esp_usb_1_6_1/enum.inc"
#endif

esp_err_t s31UsbHostInstall(const usb_host_config_t *config)
{
    printf("USB host configuration descriptor limit: %u bytes\n", (unsigned)CONFIG_USB_HOST_CONTROL_TRANSFER_MAX_SIZE);
    return usb_host_install(config);
}
