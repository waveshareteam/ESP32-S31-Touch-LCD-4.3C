#include <Arduino.h>
#include <atomic>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "S31Usb.h"
#include "usb/usb_host.h"

#define USB_HOST_PRIORITY 20

static std::atomic<unsigned> devices_seen{0};

unsigned usbDevicesSeen(void)
{
    return devices_seen.load();
}

static usb_host_client_handle_t s_client;
static s31_usb_event_callback_t s_callback;

static const char *usb_speed_text(usb_speed_t speed)
{
    switch (speed) {
    case USB_SPEED_LOW:
        return "low";
    case USB_SPEED_FULL:
        return "full";
    case USB_SPEED_HIGH:
        return "high";
    default:
        return "unknown";
    }
}

static void client_event(const usb_host_client_event_msg_t *event, void *arg)
{
    (void)arg;
    if (event->event == USB_HOST_CLIENT_EVENT_NEW_DEV) {
        usb_device_handle_t device = NULL;
        uint8_t address = event->new_dev.address;
        esp_err_t ret = usb_host_device_open(s_client, address, &device);
        if (ret != ESP_OK) {
            Serial.printf("USB device %u open failed: %s\n", address, esp_err_to_name(ret));
            if (s_callback) {
                s_callback(true, ret, nullptr, "unknown");
            }
            return;
        }
        ++devices_seen;
        usb_device_info_t info = {};
        ret = usb_host_device_info(device, &info);
        const char *speed = ret == ESP_OK ? usb_speed_text(info.speed) : "unknown";
        if (ret == ESP_OK) {
            Serial.printf("USB device %u speed=%s config=%u\n", address,
                          usb_speed_text(info.speed), info.bConfigurationValue);
        } else {
            Serial.printf("USB device %u info failed: %s\n", address, esp_err_to_name(ret));
        }
        const usb_device_desc_t *descriptor = NULL;
        ret = usb_host_get_device_descriptor(device, &descriptor);
        if (ret == ESP_OK) {
            Serial.printf("USB device %u VID=0x%04x PID=0x%04x class=0x%02x\n",
                          address, descriptor->idVendor, descriptor->idProduct, descriptor->bDeviceClass);
        } else {
            Serial.printf("USB device %u descriptor failed: %s\n", address, esp_err_to_name(ret));
        }
        if (s_callback) {
            s_callback(true, ret, descriptor, speed);
        }
    } else if (event->event == USB_HOST_CLIENT_EVENT_DEV_GONE) {
        usb_host_device_close(s_client, event->dev_gone.dev_hdl);
        Serial.println("USB device disconnected");
        if (s_callback) {
            s_callback(false, ESP_OK, nullptr, "unknown");
        }
    }
}

static void library_task(void *arg)
{
    (void)arg;
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    while (true) {
        uint32_t flags = 0;
        usb_host_lib_handle_events(portMAX_DELAY, &flags);
        if (flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) {
            usb_host_device_free_all();
        }
    }
}

static void client_task(void *arg)
{
    (void)arg;
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    while (true) {
        usb_host_client_handle_events(s_client, portMAX_DELAY);
    }
}

esp_err_t beginUsbMonitor(void)
{
    return beginUsbMonitorWithCallback(nullptr);
}

esp_err_t beginUsbMonitorWithCallback(s31_usb_event_callback_t callback)
{
    TaskHandle_t library_worker = NULL;
    TaskHandle_t client_worker = NULL;
    if (xTaskCreate(library_task, "usb_lib", 4096, NULL, USB_HOST_PRIORITY,
                    &library_worker) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    if (xTaskCreate(client_task, "usb_client", 4096, NULL, USB_HOST_PRIORITY - 1,
                    &client_worker) != pdPASS) {
        vTaskDelete(library_worker);
        return ESP_ERR_NO_MEM;
    }

    usb_host_config_t host_config = {};
    host_config.root_port_unpowered = true;
    host_config.enum_filter_cb = s31UsbSelectFirstConfiguration;
    host_config.intr_flags = ESP_INTR_FLAG_LEVEL1;
    esp_err_t ret = s31UsbHostInstall(&host_config);
    if (ret == ESP_OK) {
        usb_host_client_config_t client_config = {};
        client_config.max_num_event_msg = 8;
        client_config.async.client_event_callback = client_event;
        ret = usb_host_client_register(&client_config, &s_client);
        if (ret == ESP_OK) {
            s_callback = callback;
            // The host only sends plug events to clients registered at enumeration time.
            ret = usb_host_lib_set_root_port_power(true);
            if (ret == ESP_OK) {
                xTaskNotifyGive(client_worker);
                xTaskNotifyGive(library_worker);
                return ESP_OK;
            }
            usb_host_client_deregister(s_client);
            s_client = NULL;
            uint32_t flags = 0;
            usb_host_lib_handle_events(0, &flags);
        }
        usb_host_uninstall();
    }
    vTaskDelete(client_worker);
    vTaskDelete(library_worker);
    return ret;
}
