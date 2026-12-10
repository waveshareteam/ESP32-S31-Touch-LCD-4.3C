#pragma once
#include <lvgl.h>

namespace s31 {
/** Start LVGL with full-frame copy or direct double buffering. Returns false on failure. */
bool beginLvgl(lv_display_render_mode_t mode = LV_DISPLAY_RENDER_MODE_FULL, uint8_t brightnessPercent = 100);
}
