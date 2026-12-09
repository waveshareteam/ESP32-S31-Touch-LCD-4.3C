#include "camera.h"
#include <stdlib.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "lvgl.h"

static esp_err_t default_font_render_text(const char *text, uint8_t **bitmap_out,
                                          int *width_out, int *height_out)
{
    if (!text || !bitmap_out || !width_out || !height_out) {
        return ESP_ERR_INVALID_ARG;
    }

    const lv_font_t *font = &lv_font_montserrat_14;

    int text_width = 0;
    const size_t character_count = strlen(text);
    for (size_t i = 0; i < character_count; i++) {
        const uint32_t letter = (uint8_t)text[i];
        const uint32_t letter_next = (i + 1 < character_count) ? (uint8_t)text[i + 1] : 0;
        text_width += lv_font_get_glyph_width(font, letter, letter_next);
    }

    const int text_height = lv_font_get_line_height(font);
    if (text_width <= 0 || text_height <= 0) {
        return ESP_ERR_INVALID_SIZE;
    }

    uint8_t *text_bitmap = heap_caps_calloc((size_t)text_width * text_height, sizeof(uint8_t),
                                            MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!text_bitmap) {
        return ESP_ERR_NO_MEM;
    }

    int pen_x = 0;
    for (size_t i = 0; i < character_count; i++) {
        const uint32_t letter = (uint8_t)text[i];
        const uint32_t letter_next = (i + 1 < character_count) ? (uint8_t)text[i + 1] : 0;
        lv_font_glyph_dsc_t glyph = {0};
        if (!lv_font_get_glyph_dsc(font, &glyph, letter, letter_next)) {
            free(text_bitmap);
            return ESP_ERR_NOT_FOUND;
        }

        if (glyph.box_w > 0 && glyph.box_h > 0) {
            lv_draw_buf_t *glyph_buf =
                lv_draw_buf_create(glyph.box_w, glyph.box_h, LV_COLOR_FORMAT_A8, LV_STRIDE_AUTO);
            if (!glyph_buf) {
                lv_font_glyph_release_draw_data(&glyph);
                free(text_bitmap);
                return ESP_ERR_NO_MEM;
            }

            if (!lv_font_get_glyph_bitmap(&glyph, glyph_buf)) {
                lv_font_glyph_release_draw_data(&glyph);
                lv_draw_buf_destroy(glyph_buf);
                free(text_bitmap);
                return ESP_FAIL;
            }
            const uint8_t *glyph_bitmap = glyph_buf->data;

            const int glyph_x = pen_x + glyph.ofs_x;
            const int glyph_y = text_height - font->base_line - glyph.box_h - glyph.ofs_y;
            for (int y = 0; y < glyph.box_h; y++) {
                const int target_y = glyph_y + y;
                if (target_y < 0 || target_y >= text_height) {
                    continue;
                }

                for (int x = 0; x < glyph.box_w; x++) {
                    const int target_x = glyph_x + x;
                    if (target_x < 0 || target_x >= text_width) {
                        continue;
                    }

                    const uint8_t alpha = glyph_bitmap[y * glyph_buf->header.stride + x];
                    uint8_t *target = &text_bitmap[target_y * text_width + target_x];
                    if (alpha > *target) {
                        *target = alpha;
                    }
                }
            }

            lv_font_glyph_release_draw_data(&glyph);
            lv_draw_buf_destroy(glyph_buf);
        } else {
            lv_font_glyph_release_draw_data(&glyph);
        }

        pen_x += glyph.adv_w;
    }

    *bitmap_out = text_bitmap;
    *width_out = text_width;
    *height_out = text_height;
    return ESP_OK;
}

esp_err_t drawCameraMessage(uint16_t *frame, int width, int height)
{
    uint8_t *bitmap = NULL;
    int text_width, text_height;
    esp_err_t ret = default_font_render_text("Camera not detected", &bitmap, &text_width, &text_height);
    if (ret != ESP_OK) {
        return ret;
    }
    memset(frame, 0, (size_t)width * height * sizeof(*frame));
    if (text_width > width || text_height > height) {
        free(bitmap);
        return ESP_ERR_INVALID_SIZE;
    }
    int left = (width - text_width) / 2;
    int top = (height - text_height) / 2;
    for (int y = 0; y < text_height; ++y) {
        for (int x = 0; x < text_width; ++x) {
            uint8_t gray = bitmap[y * text_width + x];
            frame[(top + y) * width + left + x] = ((gray & 0xf8) << 8) | ((gray & 0xfc) << 3) | (gray >> 3);
        }
    }
    free(bitmap);
    return ESP_OK;
}
