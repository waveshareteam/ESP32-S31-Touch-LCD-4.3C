#include "S31Board.h"
#include <Wire.h>
#include "esp32-hal-i2c.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_panel_ops.h"

namespace s31 {
static esp_lcd_panel_handle_t panel;
static uint16_t *buffers[2];
static int nextBuffer = 1;
static SemaphoreHandle_t frameDone;

static bool IRAM_ATTR onFrame(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *, void *) {
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR(frameDone, &wake);
    return wake == pdTRUE;
}

bool beginDisplay() {
    esp_lcd_rgb_panel_config_t cfg = {};
    cfg.clk_src = LCD_CLK_SRC_DEFAULT;
    cfg.timings.pclk_hz = 26000000;
    cfg.timings.h_res = width;
    cfg.timings.v_res = height;
    cfg.timings.hsync_pulse_width = cfg.timings.vsync_pulse_width = 4;
    cfg.timings.hsync_back_porch = cfg.timings.hsync_front_porch = 8;
    cfg.timings.vsync_back_porch = cfg.timings.vsync_front_porch = 8;
    cfg.timings.flags.pclk_active_neg = true;
    cfg.data_width = 16;
    cfg.in_color_format = LCD_COLOR_FMT_RGB565;
    cfg.out_color_format = LCD_COLOR_FMT_RGB565;
    cfg.num_fbs = 2;
    cfg.dma_burst_size = 128;
    cfg.hsync_gpio_num = gpio_num_t(hsync);
    cfg.vsync_gpio_num = gpio_num_t(vsync);
    cfg.de_gpio_num = gpio_num_t(de);
    cfg.pclk_gpio_num = gpio_num_t(pclk);
    cfg.disp_gpio_num = GPIO_NUM_NC;
    for (int i = 0; i < 16; ++i) {
        cfg.data_gpio_nums[i] = gpio_num_t(rgbPins[i]);
    }
    cfg.flags.fb_in_psram = true;
    frameDone = xSemaphoreCreateBinary();
    esp_lcd_rgb_panel_event_callbacks_t callbacks = {};
    callbacks.on_frame_buf_complete = onFrame;
    if (!frameDone || esp_lcd_new_rgb_panel(&cfg, &panel) != ESP_OK ||
        esp_lcd_rgb_panel_register_event_callbacks(panel, &callbacks, nullptr) != ESP_OK ||
        esp_lcd_panel_reset(panel) != ESP_OK || esp_lcd_panel_init(panel) != ESP_OK ||
        esp_lcd_rgb_panel_get_frame_buffer(panel, 2, (void **)&buffers[0], (void **)&buffers[1]) != ESP_OK) {
        return false;
    }
    pinMode(backlight, OUTPUT);
    digitalWrite(backlight, LOW);
    return true;
}

uint16_t *backBuffer() {
    return buffers[nextBuffer];
}

bool present() {
    // The DMA link-switch interrupt can fire before draw_bitmap returns.
    xSemaphoreTake(frameDone, 0);
    if (esp_lcd_panel_draw_bitmap(panel, 0, 0, width, height, backBuffer()) != ESP_OK) {
        return false;
    }
    if (!xSemaphoreTake(frameDone, pdMS_TO_TICKS(150))) {
        return false;
    }
    nextBuffer ^= 1;
    return true;
}

static bool touchRead(uint16_t reg, uint8_t *data, size_t count) {
    // Read directly into the touch buffer; the sensor task also reads from Wire's shared RX buffer.
    const uint8_t address[] = {uint8_t(reg >> 8), uint8_t(reg)};
    size_t received = 0;
    return i2cWriteReadNonStop(Wire.getBusNum(), 0x5d, address, sizeof(address), data,
                               count, Wire.getTimeOut(), &received) == ESP_OK && received == count;
}

bool readTouch(uint16_t &x, uint16_t &y) {
    static bool pressed = false;
    static uint16_t lastX, lastY;
    uint8_t status;
    if (!touchRead(0x814e, &status, 1)) {
        return false;
    }
    if (!(status & 0x80)) {
        x = lastX;
        y = lastY;
        return pressed;
    }
    uint8_t point[4];
    pressed = (status & 15) && touchRead(0x8150, point, sizeof(point));
    Wire.beginTransmission(0x5d);
    const uint8_t acknowledge[] = {0x81, 0x4e, 0};
    Wire.write(acknowledge, sizeof(acknowledge));
    if (Wire.endTransmission() || !pressed) {
        return false;
    }
    x = lastX = point[0] | (point[1] << 8);
    y = lastY = point[2] | (point[3] << 8);
    pressed = x < width && y < height;
    return pressed;
}
}
