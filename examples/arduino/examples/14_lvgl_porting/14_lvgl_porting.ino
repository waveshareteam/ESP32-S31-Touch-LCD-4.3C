// Touch the LVGL controls to interact with the photo, animation and generated RGB565 video.
#include <S31Board.h>
#include <S31Lvgl.h>
#include "app_media.h"
#include "app_ui.h"
#include "media_settings.h"

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginLvgl() && app_media_init() == ESP_OK, "LVGL media");
    app_ui_create();
    app_ui_start();
}

void loop() {
    static uint32_t frame, lastFrameMs;
    if (millis() - lastFrameMs >= 1000 / MEDIA_FPS) {
        app_media_render_video_frame(frame++);
        app_ui_notify_video_frame();
        lastFrameMs = millis();
    }
    lv_timer_handler();
    delay(2);
}
