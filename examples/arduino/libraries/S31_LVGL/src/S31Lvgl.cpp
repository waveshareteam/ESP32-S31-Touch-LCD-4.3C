#include "S31Lvgl.h"
#include <S31Board.h>
#include "esp_heap_caps.h"

namespace s31 {
// LVGL renders a complete image before the panel switches its scanout buffer.
static void flushDisplay(lv_display_t *display, const lv_area_t *, uint8_t *pixels) {
    memcpy(backBuffer(), pixels, width * height * sizeof(uint16_t));
    require(present(), "LVGL display refresh");
    lv_display_flush_ready(display);
}

static void flushDirect(lv_display_t *display, const lv_area_t *, uint8_t *) {
    if (lv_display_flush_is_last(display)) {
        require(present(), "LVGL direct frame switch");
    }
    lv_display_flush_ready(display);
}

static void pollTouch(lv_indev_t *, lv_indev_data_t *data) {
    uint16_t x, y;
    if (readTouch(x, y)) {
        data->point.x = x;
        data->point.y = y;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

bool beginLvgl(lv_display_render_mode_t mode, uint8_t brightnessPercent) {
    if (mode != LV_DISPLAY_RENDER_MODE_FULL && mode != LV_DISPLAY_RENDER_MODE_DIRECT) {
        return false;
    }
    wakeTouch();
    if (!beginBus() || !beginDisplay(brightnessPercent)) {
        return false;
    }
    lv_init();
    lv_tick_set_cb([]() -> uint32_t { return millis(); });
    size_t bytes = width * height * sizeof(uint16_t);
    lv_display_t *display = lv_display_create(width, height);
    lv_indev_t *touch = lv_indev_create();
    if (!display || !touch) {
        return false;
    }
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    if (mode == LV_DISPLAY_RENDER_MODE_DIRECT) {
        // LVGL starts with the back buffer and swaps only after the final dirty area.
        lv_display_set_buffers(display, backBuffer(), frontBuffer(), bytes, mode);
        lv_display_set_flush_cb(display, flushDirect);
    } else {
        void *render = heap_caps_aligned_alloc(64, bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!render) {
            return false;
        }
        lv_display_set_buffers(display, render, nullptr, bytes, mode);
        lv_display_set_flush_cb(display, flushDisplay);
    }
    lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(touch, pollTouch);
    return true;
}
}
