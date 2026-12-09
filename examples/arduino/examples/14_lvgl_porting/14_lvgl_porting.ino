// Touch the LVGL controls to interact with the photo, animation and generated RGB565 video.
#include <S31Board.h>
#include <S31Lvgl.h>
#include "app_media.h"
#include "app_ui.h"
#include "media_settings.h"

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginLvgl(LV_DISPLAY_RENDER_MODE_DIRECT, 60), "LVGL display");
    s31::require(app_media_init() == ESP_OK, "LVGL media");
    app_ui_create();
    app_ui_start();
}

void loop() {
    static uint32_t frame, lastFrameMs;
    const uint32_t periodMs = app_ui_turbo_enabled() ? 1000 / MEDIA_FPS : 66;
    const uint32_t now = millis();
    const uint32_t elapsed = now - lastFrameMs;
    if (frame == 0 || elapsed >= periodMs) {
        // Keep the next deadline independent of rendering time and skip missed slots.
        lastFrameMs = frame == 0 ? now : now - elapsed % periodMs;
        app_media_render_video_frame(frame++);
        app_ui_notify_video_frame();
    }
    lv_timer_handler();
    delay(2);
}
