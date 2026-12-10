/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "camera.h"
#include <S31Usb.h>
#include <stdio.h>
#include <stdatomic.h>

#include "esp_check.h"
#include "esp_heap_caps.h"
#include "driver/jpeg_decode.h"


#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "usb/usb_host.h"
#include "usb/uvc_host.h"

#define CAMERA_H_RES                    640
#define CAMERA_V_RES                    480
#define CAMERA_FPS                      30
#define CAMERA_FORMAT                   UVC_VS_FORMAT_MJPEG



#define USB_TASK_PRIORITY               15
#define FRAME_TASK_PRIORITY             5
#define FRAME_TASK_STACK_SIZE           (8 * 1024)
#define FRAME_QUEUE_LEN                 1

#define UVC_FRAME_BUFFER_COUNT          4
#define UVC_URB_COUNT                   5
#define UVC_URB_SIZE                    (16 * 1024)

/* Decode one frame out of N. Use 1 for maximum preview rate if the board can keep up. */
#define DECODE_EVERY_NTH_FRAME          3


#if CONFIG_FREERTOS_UNICORE
#define USB_TASK_CORE                   0
#define FRAME_TASK_CORE                 0
#else
#define USB_TASK_CORE                   0
#define FRAME_TASK_CORE                 1
#endif

#define DWFRAMEINTERVAL_TO_FPS(interval) (((interval) != 0) ? 10000000.0f / (float)(interval) : 0.0f)

static const char *TAG = "usb_camera";

static QueueHandle_t s_frame_queue;
static size_t s_rgb_size;
static uint8_t *s_rgb565_buf;
static jpeg_decoder_handle_t s_jpeg_dec;
static atomic_bool s_streaming;
static uint32_t s_rx_frame_count;

static bool camera_frame_cb(const uvc_host_frame_t *frame, void *user_ctx);
static void camera_stream_cb(const uvc_host_stream_event_data_t *event, void *user_ctx);
static void camera_driver_cb(const uvc_host_driver_event_data_t *event, void *user_ctx);

static const uvc_host_stream_format_t s_preferred_formats[] = {
    {
        .h_res = CAMERA_H_RES,
        .v_res = CAMERA_V_RES,
        .fps = CAMERA_FPS,
        .format = CAMERA_FORMAT,
    },
    {
        .h_res = CAMERA_H_RES,
        .v_res = CAMERA_V_RES,
        .fps = 15,
        .format = CAMERA_FORMAT,
    },
    {
        .h_res = CAMERA_H_RES,
        .v_res = CAMERA_V_RES,
        .fps = 0,
        .format = CAMERA_FORMAT,
    },

};

static const uvc_host_stream_config_t s_stream_config = {
    .event_cb = camera_stream_cb,
    .frame_cb = camera_frame_cb,
    .user_ctx = &s_frame_queue,
    .usb = {
        .vid = UVC_HOST_ANY_VID,
        .pid = UVC_HOST_ANY_PID,
        .uvc_stream_index = 0,
    },
    .vs_format = {
        .h_res = CAMERA_H_RES,
        .v_res = CAMERA_V_RES,
        .fps = CAMERA_FPS,
        .format = CAMERA_FORMAT,
    },
    .advanced = {
        .number_of_frame_buffers = UVC_FRAME_BUFFER_COUNT,
        .frame_size = 0,
        .frame_heap_caps = MALLOC_CAP_SPIRAM,
        .number_of_urbs = UVC_URB_COUNT,
        .urb_size = UVC_URB_SIZE,
    },
};

static const char *format_to_name(enum uvc_host_stream_format format)
{
    switch (format) {
    case UVC_VS_FORMAT_MJPEG:
        return "MJPEG";
    case UVC_VS_FORMAT_YUY2:
        return "YUY2";
    case UVC_VS_FORMAT_H264:
        return "H264";
    case UVC_VS_FORMAT_H265:
        return "H265";
    case UVC_VS_FORMAT_NV12:
        return "NV12";
    default:
        return "UNKNOWN";
    }
}

static void log_stream_format(const char *prefix, const uvc_host_stream_format_t *format)
{
    if (format->fps > 0.0f) {
        printf("%s %s %ux%u@%.1ffps\n", prefix, format_to_name(format->format),
                 format->h_res, format->v_res, format->fps);
    } else {
        printf("%s %s %ux%u@default fps\n", prefix, format_to_name(format->format),
                 format->h_res, format->v_res);
    }
}

static esp_err_t draw_camera_frame(const uvc_host_frame_t *frame)
{
    jpeg_decode_picture_info_t info = {0};
    ESP_RETURN_ON_ERROR(jpeg_decoder_get_info(frame->data, frame->data_len, &info), TAG, "JPEG header");
    ESP_RETURN_ON_FALSE(info.width == CAMERA_H_RES && info.height == CAMERA_V_RES,
                        ESP_ERR_INVALID_SIZE, TAG, "unexpected JPEG dimensions");
    const jpeg_decode_cfg_t config = {
        .output_format = JPEG_DECODE_OUT_FORMAT_RGB565,
        .rgb_order = JPEG_DEC_RGB_ELEMENT_ORDER_BGR,
        .conv_std = JPEG_YUV_RGB_CONV_STD_BT601,
    };
    uint32_t written = 0;
    ESP_RETURN_ON_ERROR(jpeg_decoder_process(s_jpeg_dec, &config, frame->data, frame->data_len,
                        s_rgb565_buf, s_rgb_size, &written), TAG, "JPEG decoding");
    ESP_RETURN_ON_FALSE(written == CAMERA_H_RES * CAMERA_V_RES * 2, ESP_ERR_INVALID_SIZE, TAG, "RGB size");
    return showCameraFrame((const uint16_t *)s_rgb565_buf, info.width, info.height);
}

static bool camera_frame_cb(const uvc_host_frame_t *frame, void *user_ctx)
{
    QueueHandle_t queue = *((QueueHandle_t *)user_ctx);

    if ((s_rx_frame_count++ % DECODE_EVERY_NTH_FRAME) != 0) {
        return true;
    }

    if (xQueueSendToBack(queue, &frame, 0) != pdPASS) {
        return true;
    }

    return false;
}

static void camera_stream_cb(const uvc_host_stream_event_data_t *event, void *user_ctx)
{
    (void)user_ctx;

    switch (event->type) {
    case UVC_HOST_TRANSFER_ERROR:
        ESP_LOGW(TAG, "USB transfer error: %s", esp_err_to_name(event->transfer_error.error));
        break;
    case UVC_HOST_DEVICE_DISCONNECTED:
        printf("UVC camera disconnected\n");
        s_streaming = false;
        break;
    case UVC_HOST_FRAME_BUFFER_OVERFLOW:
        ESP_LOGW(TAG, "Frame buffer overflow");
        break;
    case UVC_HOST_FRAME_BUFFER_UNDERFLOW:
        ESP_LOGW(TAG, "Frame buffer underflow");
        break;
    default:
        ESP_LOGD(TAG, "UVC stream event: %d", event->type);
        break;
    }
}

static void camera_driver_cb(const uvc_host_driver_event_data_t *event, void *user_ctx)
{
    (void)user_ctx;

    if (event->type != UVC_HOST_DRIVER_EVENT_DEVICE_CONNECTED) {
        return;
    }

    printf("UVC camera connected, addr=%u, stream_index=%u\n",
             event->device_connected.dev_addr, event->device_connected.uvc_stream_index);

    size_t format_count = event->device_connected.frame_info_num;
    if (format_count == 0) {
        return;
    }

    uvc_host_frame_info_t *formats = calloc(format_count, sizeof(uvc_host_frame_info_t));
    if (!formats) {
        ESP_LOGW(TAG, "No memory to list camera formats");
        return;
    }

    esp_err_t ret = uvc_host_get_frame_list(event->device_connected.dev_addr,
                                            event->device_connected.uvc_stream_index,
                                            (uvc_host_frame_info_t (*)[])formats,
                                            &format_count);
    if (ret == ESP_OK) {
        for (size_t i = 0; i < format_count; i++) {
            printf("Camera format[%u]: %s %ux%u default %.1ffps\n",
                     (unsigned)i, format_to_name(formats[i].format),
                     formats[i].h_res, formats[i].v_res,
                     DWFRAMEINTERVAL_TO_FPS(formats[i].default_interval));
        }
    } else {
        ESP_LOGW(TAG, "Failed to read camera format list: %s", esp_err_to_name(ret));
    }

    free(formats);
}

static bool log_usb_device(const usb_device_desc_t *descriptor, uint8_t *configuration)
{
    printf("USB device descriptor: VID=%04x PID=%04x\n", descriptor->idVendor, descriptor->idProduct);
    return s31UsbSelectFirstConfiguration(descriptor, configuration);
}

static esp_err_t install_camera_host(void)
{
    const usb_host_config_t host_config = {
        .skip_phy_setup = false,
        .root_port_unpowered = false,
        .intr_flags = ESP_INTR_FLAG_LOWMED,
        .enum_filter_cb = log_usb_device,
    };
    printf("Installing USB host on core %d (J3)\n", (int)xPortGetCoreID());
    ESP_RETURN_ON_ERROR(s31UsbHostInstall(&host_config), TAG, "USB host install");

    const uvc_host_driver_config_t uvc_config = {
        .driver_task_stack_size = 6 * 1024,
        .driver_task_priority = USB_TASK_PRIORITY + 1,
        .xCoreID = USB_TASK_CORE,
        .create_background_task = true,
        .event_cb = camera_driver_cb,
    };
    esp_err_t ret = uvc_host_install(&uvc_config);
    if (ret != ESP_OK) {
        uint32_t flags = 0;
        usb_host_lib_set_root_port_power(false);
        usb_host_lib_handle_events(0, &flags);
        ESP_ERROR_CHECK_WITHOUT_ABORT(usb_host_uninstall());
    }
    return ret;
}

static void usb_host_task(void *arg)
{
    QueueHandle_t startup = (QueueHandle_t)arg;
    // Allocate the host interrupt on the core that processes the root-port events.
    esp_err_t ret = install_camera_host();
    xQueueSend(startup, &ret, portMAX_DELAY);
    if (ret != ESP_OK) {
        vTaskDelete(NULL);
        return;
    }

    while (true) {
        uint32_t event_flags = 0;
        ESP_ERROR_CHECK(usb_host_lib_handle_events(portMAX_DELAY, &event_flags));

        if (event_flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) {
            ESP_ERROR_CHECK(usb_host_device_free_all());
        }
    }
}

static void return_queued_frames(uvc_host_stream_hdl_t stream)
{
    uvc_host_frame_t *frame = NULL;

    while (xQueueReceive(s_frame_queue, &frame, 0) == pdPASS) {
        uvc_host_frame_return(stream, frame);
    }
}

static void preview_stream(uvc_host_stream_hdl_t stream)
{
    uint32_t frame_count = 0;
    int64_t start_us = esp_timer_get_time();

    while (s_streaming) {
        uvc_host_frame_t *frame = NULL;
        if (xQueueReceive(s_frame_queue, &frame, pdMS_TO_TICKS(5000)) != pdPASS) {
            ESP_LOGW(TAG, "No frame received");
            continue;
        }

        esp_err_t ret = draw_camera_frame(frame);
        uvc_host_frame_return(stream, frame);

        vTaskDelay(1);

        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "Draw frame failed: %s", esp_err_to_name(ret));
            continue;
        }

        frame_count++;
        int64_t now_us = esp_timer_get_time();
        if (now_us - start_us >= 3000000) {
            double fps = frame_count * 1000000.0 / (double)(now_us - start_us);
            printf("LCD preview FPS: %.1f\n", fps);
            frame_count = 0;
            start_us = now_us;
        }
    }
}

static esp_err_t open_stream(uvc_host_stream_hdl_t *stream)
{
    uvc_host_stream_config_t config = s_stream_config;

    for (size_t i = 0; i < sizeof(s_preferred_formats) / sizeof(s_preferred_formats[0]); i++) {
        config.vs_format = s_preferred_formats[i];
        log_stream_format("Opening UVC stream", &config.vs_format);

        esp_err_t ret = uvc_host_stream_open(&config, pdMS_TO_TICKS(5000), stream);
        if (ret == ESP_OK) {
            return ESP_OK;
        }

        ESP_LOGW(TAG, "Open candidate %u failed: %s", (unsigned)i, esp_err_to_name(ret));
    }

    return ESP_ERR_NOT_FOUND;
}

static void frame_task(void *arg)
{
    (void)arg;
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    while (true) {
        uvc_host_stream_hdl_t stream = NULL;
        esp_err_t ret = open_stream(&stream);
        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "No matching UVC stream, retrying");
            vTaskDelay(pdMS_TO_TICKS(3000));
            continue;
        }

        uvc_host_stream_format_t selected = {0};
        if (uvc_host_stream_format_get(stream, &selected) == ESP_OK) {
            log_stream_format("Selected UVC stream", &selected);
        }

        s_streaming = true;
        ret = uvc_host_stream_start(stream);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Stream start failed: %s", esp_err_to_name(ret));
            s_streaming = false;
            uvc_host_stream_close(stream);
            clearCameraScreen();
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        preview_stream(stream);

        printf("Stopping UVC stream\n");
        uvc_host_stream_stop(stream);
        return_queued_frames(stream);
        uvc_host_stream_close(stream);
        clearCameraScreen();
    }
}

esp_err_t startCamera(void)
{
    esp_err_t ret = ESP_OK;
    QueueHandle_t startup = NULL;
    TaskHandle_t frame_task_handle = NULL;

    const jpeg_decode_engine_cfg_t engine_config = {.timeout_ms = 100};
    ret = jpeg_new_decoder_engine(&engine_config, &s_jpeg_dec);
    if (ret != ESP_OK) {
        return ret;
    }
    const jpeg_decode_memory_alloc_cfg_t memory = {.buffer_direction = JPEG_DEC_ALLOC_OUTPUT_BUFFER};
    s_rgb565_buf = jpeg_alloc_decoder_mem(CAMERA_H_RES * CAMERA_V_RES * 2, &memory, &s_rgb_size);
    if (!s_rgb565_buf) {
        ret = ESP_ERR_NO_MEM;
        goto cleanup;
    }

    s_frame_queue = xQueueCreate(FRAME_QUEUE_LEN, sizeof(uvc_host_frame_t *));
    if (!s_frame_queue) {
        ret = ESP_ERR_NO_MEM;
        goto cleanup;
    }

    startup = xQueueCreate(1, sizeof(esp_err_t));
    if (!startup) {
        ret = ESP_ERR_NO_MEM;
        goto cleanup;
    }
    if (xTaskCreatePinnedToCore(frame_task, "frame_hdl", FRAME_TASK_STACK_SIZE, NULL,
                                FRAME_TASK_PRIORITY, &frame_task_handle,
                                FRAME_TASK_CORE) != pdPASS) {
        ret = ESP_ERR_NO_MEM;
        goto cleanup;
    }
    if (xTaskCreatePinnedToCore(usb_host_task, "usb_host", 4096, startup, USB_TASK_PRIORITY,
                                NULL, USB_TASK_CORE) != pdPASS) {
        ret = ESP_ERR_NO_MEM;
        goto cleanup;
    }
    xQueueReceive(startup, &ret, portMAX_DELAY);
    if (ret != ESP_OK) {
        goto cleanup;
    }
    xTaskNotifyGive(frame_task_handle);
    vQueueDelete(startup);
    return ESP_OK;

cleanup:
    if (frame_task_handle) {
        vTaskDelete(frame_task_handle);
    }
    if (startup) {
        vQueueDelete(startup);
    }
    if (s_frame_queue) {
        vQueueDelete(s_frame_queue);
        s_frame_queue = NULL;
    }
    free(s_rgb565_buf);
    s_rgb565_buf = NULL;
    jpeg_del_decoder_engine(s_jpeg_dec);
    return ret;
}
