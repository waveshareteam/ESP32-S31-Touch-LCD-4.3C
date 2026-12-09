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

bool beginDisplay(uint8_t brightnessPercent) {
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
    return setDisplayBrightness(brightnessPercent);
}

bool setDisplayBrightness(uint8_t percent) {
    static bool pwmEnabled = false;
    if (percent > 100) {
        return false;
    }
    if (!pwmEnabled) {
        if (percent == 0 || percent == 100) {
            pinMode(backlight, OUTPUT);
            digitalWrite(backlight, percent ? LOW : HIGH);
            return true;
        }
        if (!ledcAttach(backlight, 5000, 10)) {
            return false;
        }
        pwmEnabled = true;
    }
    // The reference board inverts the 10-bit PWM output.
    return ledcWrite(backlight, 1023 - (percent * 1023 / 100));
}

uint16_t *backBuffer() {
    return buffers[nextBuffer];
}

uint16_t *frontBuffer() {
    return buffers[nextBuffer ^ 1];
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

enum class TouchReport { error, unchanged, ready };

static TouchReport readTouchReport(TouchPoint *points, size_t &count) {
    uint8_t status;
    count = 0;
    if (!touchRead(0x814e, &status, 1)) {
        return TouchReport::error;
    }
    if (!(status & 0x80)) {
        return TouchReport::unchanged;
    }
    uint8_t contacts = status & 0x0f;
    uint8_t records[maxTouchPoints * 8];
    if (contacts > maxTouchPoints) {
        contacts = 0;
    }
    if (contacts && !touchRead(0x814f, records, contacts * 8)) {
        return TouchReport::error;
    }
    Wire.beginTransmission(0x5d);
    const uint8_t acknowledge[] = {0x81, 0x4e, 0};
    Wire.write(acknowledge, sizeof(acknowledge));
    if (Wire.endTransmission()) {
        return TouchReport::error;
    }
    for (size_t i = 0; i < contacts; ++i) {
        const uint8_t *p = records + i * 8;
        TouchPoint point = {uint16_t(p[1] | p[2] << 8), uint16_t(p[3] | p[4] << 8),
                            uint16_t(p[5] | p[6] << 8)};
        if (point.x < width && point.y < height) {
            points[count++] = point;
        }
    }
    return TouchReport::ready;
}

size_t readTouchPoints(TouchPoint (&points)[maxTouchPoints]) {
    size_t count;
    readTouchReport(points, count);
    return count;
}

bool readTouch(uint16_t &x, uint16_t &y) {
    static bool pressed;
    static TouchPoint last;
    TouchPoint points[maxTouchPoints];
    size_t count;
    // A ready zero-contact report or a bus error releases the pointer.
    if (readTouchReport(points, count) != TouchReport::unchanged) {
        pressed = count != 0;
        if (pressed) {
            last = points[0];
        }
    }
    x = last.x;
    y = last.y;
    return pressed;
}
}
