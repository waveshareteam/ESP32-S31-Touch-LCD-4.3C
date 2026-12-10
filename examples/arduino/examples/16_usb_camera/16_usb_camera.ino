// Plug a 640 x 480 MJPEG UVC camera into Host. Use the UART connector for the 115200 baud monitor.
#include <S31Board.h>
#include <lvgl.h>
#include "camera.h"

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginDisplay(60), "RGB LCD");
    lv_init();  // The waiting message uses the reference Montserrat 14 glyphs.
    clearCameraScreen();
    s31::require(startCamera() == ESP_OK, "UVC preview");
}

void loop() {
    delay(100);  // USB callbacks and a frame task drive the preview.
}

void clearCameraScreen() {
    s31::require(drawCameraMessage(s31::backBuffer(), s31::width, s31::height) == ESP_OK, "camera message");
    s31::require(s31::present(), "camera message frame");
    // Only the centered preview will be overwritten, so clear the margins of the other buffer too.
    memset(s31::backBuffer(), 0, s31::width * s31::height * sizeof(uint16_t));
}

esp_err_t showCameraFrame(const uint16_t *pixels, unsigned width, unsigned height) {
    if (width > s31::width || height > s31::height) {
        return ESP_ERR_INVALID_SIZE;
    }
    const unsigned x = (s31::width - width) / 2;
    const unsigned y = (s31::height - height) / 2;
    uint16_t *destination = s31::backBuffer() + y * s31::width + x;
    for (unsigned row = 0; row < height; ++row) {
        memcpy(destination, pixels, width * sizeof(uint16_t));
        pixels += width;
        destination += s31::width;
    }
    return s31::present() ? ESP_OK : ESP_ERR_TIMEOUT;
}
