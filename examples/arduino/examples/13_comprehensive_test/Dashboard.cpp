/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Unlicense OR CC0-1.0
 */

#include "Dashboard.h"
#include <S31Board.h>
#include <S31Lvgl.h>
#include <inttypes.h>
#include <mutex>

static std::mutex uiMutex;
static uint32_t s_touch_count;

typedef struct {
    const char *name;
    test_state_t state;
    char detail[96];
} test_item_t;

static test_item_t s_items[ITEM_COUNT] = {
    {"WIFI"},
    {"RTC"},
    {"IMU"},
    {"BQ27220"},
    {"TF CARD"},
    {"RS485"},
    {"CANFD"},
    {"LCD"},
    {"TOUCH"},
    {"MIC"},
    {"SPEAKER"},
    {"USB HOST"},
};

static const char *state_text(test_state_t state)
{
    switch (state) {
    case TEST_PASS:
        return "PASS";
    case TEST_FAIL:
        return "FAIL";
    case TEST_RUNNING:
        return "RUN";
    case TEST_MANUAL:
        return "MANUAL";
    case TEST_SKIP:
        return "SKIP";
    case TEST_PENDING:
    default:
        return "PENDING";
    }
}

#define TOUCH_MAX_POINTS  5
#define TOUCH_DOT_HISTORY 24
#define HEADER_HEIGHT     66

typedef struct {
    lv_obj_t *card;
    lv_obj_t *stripe;
    lv_obj_t *name;
    lv_obj_t *state;
    lv_obj_t *detail;
} ui_item_view_t;

static bool s_ui_ready;
static ui_item_view_t s_ui_items[ITEM_COUNT];
static lv_obj_t *s_summary_label;
static lv_obj_t *s_status_label;
static lv_obj_t *s_progress_bar;
static lv_obj_t *s_log_label;
static lv_obj_t *s_mic_label;
static lv_obj_t *s_mic_bar_l;
static lv_obj_t *s_mic_bar_r;
static lv_obj_t *s_touch_count_label;
static lv_obj_t *s_touch_layer;
static lv_obj_t *s_touch_dots[TOUCH_DOT_HISTORY];
static uint8_t s_touch_dot_index;
constexpr int s_lcd_width = s31::width;
constexpr int s_lcd_height = s31::height;

static lv_color_t ui_state_color(test_state_t state)
{
    switch (state) {
    case TEST_PASS:
        return lv_color_hex(0x36d399);
    case TEST_FAIL:
        return lv_color_hex(0xf87171);
    case TEST_RUNNING:
        return lv_color_hex(0xfbbf24);
    case TEST_MANUAL:
        return lv_color_hex(0x38bdf8);
    case TEST_SKIP:
        return lv_color_hex(0x94a3b8);
    case TEST_PENDING:
    default:
        return lv_color_hex(0x64748b);
    }
}

static void ui_count_states(int *pass, int *fail, int *manual, int *skip, int *running, int *pending)
{
    *pass = 0;
    *fail = 0;
    *manual = 0;
    *skip = 0;
    *running = 0;
    *pending = 0;

    for (int i = 0; i < ITEM_COUNT; i++) {
        switch (s_items[i].state) {
        case TEST_PASS:
            (*pass)++;
            break;
        case TEST_FAIL:
            (*fail)++;
            break;
        case TEST_MANUAL:
            (*manual)++;
            break;
        case TEST_SKIP:
            (*skip)++;
            break;
        case TEST_RUNNING:
            (*running)++;
            break;
        case TEST_PENDING:
        default:
            (*pending)++;
            break;
        }
    }
}

static void ui_refresh_summary_locked(void)
{
    if (!s_ui_ready) {
        return;
    }

    int pass = 0;
    int fail = 0;
    int manual = 0;
    int skip = 0;
    int running = 0;
    int pending = 0;
    ui_count_states(&pass, &fail, &manual, &skip, &running, &pending);

    int complete = pass + fail + manual + skip;
    lv_bar_set_value(s_progress_bar, complete * 100 / ITEM_COUNT, LV_ANIM_ON);
    lv_label_set_text_fmt(s_summary_label, "PASS %d   FAIL %d   MANUAL %d   SKIP %d",
                          pass, fail, manual, skip);

    if (fail > 0) {
        lv_label_set_text(s_status_label, "FAILURES DETECTED");
        lv_obj_set_style_text_color(s_status_label, ui_state_color(TEST_FAIL), 0);
    } else if (running > 0 || pending > 0) {
        lv_label_set_text(s_status_label, "AUTO TEST RUNNING");
        lv_obj_set_style_text_color(s_status_label, ui_state_color(TEST_RUNNING), 0);
    } else {
        lv_label_set_text(s_status_label, "AUTO TEST COMPLETE");
        lv_obj_set_style_text_color(s_status_label, ui_state_color(TEST_PASS), 0);
    }
}

static void ui_refresh_item_locked(test_item_id_t id)
{
    if (!s_ui_ready || id >= ITEM_COUNT || !s_ui_items[id].card) {
        return;
    }

    ui_item_view_t *view = &s_ui_items[id];
    lv_color_t color = ui_state_color(s_items[id].state);
    lv_obj_set_style_bg_color(view->stripe, color, 0);
    lv_obj_set_style_border_color(view->card, color, 0);
    lv_obj_set_style_text_color(view->state, color, 0);
    lv_label_set_text(view->name, s_items[id].name);
    lv_label_set_text(view->state, state_text(s_items[id].state));
    lv_label_set_text(view->detail, s_items[id].detail[0] ? s_items[id].detail : "waiting");
}

static void ui_refresh_all_locked(void)
{
    if (!s_ui_ready) {
        return;
    }

    for (int i = 0; i < ITEM_COUNT; i++) {
        ui_refresh_item_locked((test_item_id_t)i);
    }
    ui_refresh_summary_locked();
}

static lv_obj_t *ui_create_label(lv_obj_t *parent, const char *text, lv_color_t color,
                                 int x, int y, int w)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, w);
    lv_obj_set_style_text_color(label, color, 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_text(label, text);
    return label;
}

static void ui_add_touch_dot_locked(int32_t x, int32_t y)
{
    if (!s_ui_ready || !s_touch_layer) {
        return;
    }

    static const uint32_t colors[TOUCH_MAX_POINTS] = {
        0x38bdf8, 0x36d399, 0xfbbf24, 0xf87171, 0xc084fc,
    };
    lv_obj_t *dot = s_touch_dots[s_touch_dot_index];
    s_touch_dot_index = (s_touch_dot_index + 1) % TOUCH_DOT_HISTORY;

    if (!dot) {
        return;
    }

    if (x < 6) {
        x = 6;
    }
    if (y < 6) {
        y = 6;
    }
    if (x > s_lcd_width - 6) {
        x = s_lcd_width - 6;
    }
    int32_t local_y = y - HEADER_HEIGHT;
    if (local_y < 6) {
        local_y = 6;
    }
    if (local_y > s_lcd_height - HEADER_HEIGHT - 6) {
        local_y = s_lcd_height - HEADER_HEIGHT - 6;
    }

    lv_obj_set_pos(dot, x - 6, local_y - 6);
    lv_obj_set_style_bg_color(dot, lv_color_hex(colors[s_touch_dot_index % TOUCH_MAX_POINTS]), 0);
    lv_obj_remove_flag(dot, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_to_index(dot, lv_obj_get_child_count(s_touch_layer) - 1);
}

static void ui_touch_event_cb(lv_event_t *event)
{
    lv_event_code_t code = lv_event_get_code(event);
    if (code != LV_EVENT_PRESSED && code != LV_EVENT_PRESSING) {
        return;
    }

    lv_indev_t *indev = lv_indev_active();
    if (!indev) {
        return;
    }

    lv_point_t point = {0};
    lv_indev_get_point(indev, &point);
    ui_add_touch_dot_locked(point.x, point.y);

    if (code == LV_EVENT_PRESSED) {
        ++s_touch_count;
        s_items[ITEM_TOUCH].state = TEST_PASS;
        snprintf(s_items[ITEM_TOUCH].detail, sizeof(s_items[ITEM_TOUCH].detail),
                 "touch count=%" PRIu32, s_touch_count);
        Serial.printf("TOUCH    PASS    count=%" PRIu32 " x=%ld y=%ld\n",
                      s_touch_count, (long)point.x, (long)point.y);
        ui_refresh_item_locked(ITEM_TOUCH);
        ui_refresh_summary_locked();
        lv_label_set_text_fmt(s_touch_count_label, "TOUCH  count:%" PRIu32, s_touch_count);
        lv_label_set_text_fmt(s_log_label, "TOUCH  x:%ld  y:%ld",
                              (long)point.x, (long)point.y);
    }
}

static void ui_create_item_card(lv_obj_t *screen, test_item_id_t id, int x, int y)
{
    ui_item_view_t *view = &s_ui_items[id];
    view->card = lv_obj_create(screen);
    lv_obj_set_pos(view->card, x, y);
    lv_obj_set_size(view->card, 244, 68);
    lv_obj_remove_flag(view->card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(view->card, 6, 0);
    lv_obj_set_style_bg_color(view->card, lv_color_hex(0x1b222b), 0);
    lv_obj_set_style_border_width(view->card, 1, 0);
    lv_obj_set_style_border_color(view->card, ui_state_color(TEST_PENDING), 0);
    lv_obj_set_style_pad_all(view->card, 0, 0);

    view->stripe = lv_obj_create(view->card);
    lv_obj_set_pos(view->stripe, 0, 0);
    lv_obj_set_size(view->stripe, 7, 68);
    lv_obj_remove_flag(view->stripe, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(view->stripe, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_radius(view->stripe, 0, 0);
    lv_obj_set_style_border_width(view->stripe, 0, 0);
    lv_obj_set_style_bg_color(view->stripe, ui_state_color(TEST_PENDING), 0);

    view->name = ui_create_label(view->card, s_items[id].name, lv_color_hex(0xf8fafc), 18, 8, 120);
    view->state = ui_create_label(view->card, state_text(s_items[id].state),
                                  ui_state_color(s_items[id].state), 160, 8, 70);
    lv_obj_set_style_text_align(view->state, LV_TEXT_ALIGN_RIGHT, 0);
    view->detail = ui_create_label(view->card, "waiting", lv_color_hex(0x94a3b8), 18, 36, 210);
}

static void ui_build_locked(void)
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_clean(screen);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x10151d), 0);
    lv_obj_set_style_text_font(screen, LV_FONT_DEFAULT, 0);

    lv_obj_t *header = lv_obj_create(screen);
    lv_obj_set_pos(header, 0, 0);
    lv_obj_set_size(header, s_lcd_width, HEADER_HEIGHT);
    lv_obj_remove_flag(header, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(header, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_radius(header, 0, 0);
    lv_obj_set_style_border_width(header, 0, 0);
    lv_obj_set_style_pad_all(header, 0, 0);
    lv_obj_set_style_bg_color(header, lv_color_hex(0x17202a), 0);

    lv_obj_t *title = ui_create_label(header, "ESP32-S31 COMPREHENSIVE TEST",
                                      lv_color_hex(0xf8fafc), 18, 4, 360);
    lv_obj_set_style_text_letter_space(title, 0, 0);

    lv_obj_t *subtitle = ui_create_label(header, "AUTO + MANUAL BOARD CHECK",
                                         lv_color_hex(0x94a3b8), 18, 27, 300);
    lv_obj_set_style_text_letter_space(subtitle, 0, 0);

    s_summary_label = ui_create_label(header, "PASS 0   FAIL 0   MANUAL 0   SKIP 0",
                                      lv_color_hex(0xe2e8f0), 420, 4, 360);
    lv_obj_set_style_text_align(s_summary_label, LV_TEXT_ALIGN_RIGHT, 0);

    s_status_label = ui_create_label(header, "AUTO TEST PENDING",
                                     ui_state_color(TEST_PENDING), 520, 27, 260);
    lv_obj_set_style_text_align(s_status_label, LV_TEXT_ALIGN_RIGHT, 0);

    s_progress_bar = lv_bar_create(header);
    lv_obj_set_pos(s_progress_bar, 18, 53);
    lv_obj_set_size(s_progress_bar, 762, 6);
    lv_bar_set_range(s_progress_bar, 0, 100);
    lv_bar_set_value(s_progress_bar, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_progress_bar, lv_color_hex(0x263241), LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_progress_bar, lv_color_hex(0x38bdf8), LV_PART_INDICATOR);

    const int start_x = 18;
    const int start_y = HEADER_HEIGHT + 12;
    const int card_w = 244;
    const int card_h = 68;
    const int gap_x = 16;
    const int gap_y = 8;
    for (int i = 0; i < ITEM_COUNT; i++) {
        int col = i % 3;
        int row = i / 3;
        ui_create_item_card(screen, (test_item_id_t)i,
                            start_x + col * (card_w + gap_x),
                            start_y + row * (card_h + gap_y));
    }

    lv_obj_t *footer = lv_obj_create(screen);
    lv_obj_set_pos(footer, 0, 390);
    lv_obj_set_size(footer, s_lcd_width, 90);
    lv_obj_remove_flag(footer, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(footer, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_radius(footer, 0, 0);
    lv_obj_set_style_border_width(footer, 0, 0);
    /* Child positions use the full 90-pixel footer, including the R bar and log. */
    lv_obj_set_style_pad_all(footer, 0, 0);
    lv_obj_set_style_bg_color(footer, lv_color_hex(0x151b24), 0);

    s_mic_label = ui_create_label(footer, "MIC  L:0  R:0", lv_color_hex(0xe2e8f0), 18, 12, 220);
    ui_create_label(footer, "L", lv_color_hex(0x94a3b8), 18, 39, 14);
    ui_create_label(footer, "R", lv_color_hex(0x94a3b8), 18, 61, 14);

    s_mic_bar_l = lv_bar_create(footer);
    lv_obj_set_pos(s_mic_bar_l, 40, 42);
    lv_obj_set_size(s_mic_bar_l, 280, 10);
    lv_bar_set_range(s_mic_bar_l, 0, 32767);
    lv_obj_set_style_bg_color(s_mic_bar_l, lv_color_hex(0x263241), LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_mic_bar_l, lv_color_hex(0x36d399), LV_PART_INDICATOR);

    s_mic_bar_r = lv_bar_create(footer);
    lv_obj_set_pos(s_mic_bar_r, 40, 64);
    lv_obj_set_size(s_mic_bar_r, 280, 10);
    lv_bar_set_range(s_mic_bar_r, 0, 32767);
    lv_obj_set_style_bg_color(s_mic_bar_r, lv_color_hex(0x263241), LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_mic_bar_r, lv_color_hex(0x38bdf8), LV_PART_INDICATOR);

    s_touch_count_label = ui_create_label(footer, "TOUCH  count:0",
                                          lv_color_hex(0xe2e8f0), 354, 12, 190);
    ui_create_label(footer, "Tap anywhere to verify GT911",
                    lv_color_hex(0x94a3b8), 354, 39, 220);

    s_log_label = ui_create_label(footer, "Waiting for test results",
                                  lv_color_hex(0x94a3b8), 18, 76, 762);

    s_touch_layer = lv_obj_create(screen);
    lv_obj_set_pos(s_touch_layer, 0, HEADER_HEIGHT);
    lv_obj_set_size(s_touch_layer, s_lcd_width, s_lcd_height - HEADER_HEIGHT);
    lv_obj_add_flag(s_touch_layer, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(s_touch_layer, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(s_touch_layer, 0, 0);
    lv_obj_set_style_border_width(s_touch_layer, 0, 0);
    lv_obj_set_style_pad_all(s_touch_layer, 0, 0);
    lv_obj_set_style_bg_opa(s_touch_layer, LV_OPA_0, 0);
    lv_obj_add_event_cb(s_touch_layer, ui_touch_event_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(s_touch_layer, ui_touch_event_cb, LV_EVENT_PRESSING, NULL);

    for (int i = 0; i < TOUCH_DOT_HISTORY; i++) {
        s_touch_dots[i] = lv_obj_create(s_touch_layer);
        lv_obj_set_size(s_touch_dots[i], 12, 12);
        lv_obj_add_flag(s_touch_dots[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(s_touch_dots[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_remove_flag(s_touch_dots[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_radius(s_touch_dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(s_touch_dots[i], 2, 0);
        lv_obj_set_style_border_color(s_touch_dots[i], lv_color_hex(0xffffff), 0);
        lv_obj_set_style_border_opa(s_touch_dots[i], LV_OPA_60, 0);
        lv_obj_set_style_bg_color(s_touch_dots[i], lv_color_hex(0x38bdf8), 0);
        lv_obj_set_style_bg_opa(s_touch_dots[i], LV_OPA_80, 0);
    }
}

bool beginDashboard()
{
    if (!s31::beginLvgl(LV_DISPLAY_RENDER_MODE_DIRECT)) {
        return false;
    }
    ui_build_locked();
    s_ui_ready = true;
    ui_refresh_all_locked();
    lv_refr_now(nullptr);
    return true;
}

void serviceDashboard()
{
    std::lock_guard<std::mutex> lock(uiMutex);
    lv_timer_handler();
}

void setResult(test_item_id_t id, test_state_t state, const char *format, ...)
{
    std::lock_guard<std::mutex> lock(uiMutex);
    test_item_t &item = s_items[id];
    item.state = state;
    va_list args;
    va_start(args, format);
    vsnprintf(item.detail, sizeof(item.detail), format, args);
    va_end(args);
    Serial.printf("%-8s %-7s %s\n", item.name, state_text(state), item.detail);
    ui_refresh_item_locked(id);
    ui_refresh_summary_locked();
    lv_label_set_text_fmt(s_log_label, "%s  %s  %s", item.name, state_text(state), item.detail);
}

void showMotion(float x, float y, float z, float gx, float gy, float gz)
{
    std::lock_guard<std::mutex> lock(uiMutex);
    snprintf(s_items[ITEM_IMU].detail, sizeof(s_items[ITEM_IMU].detail),
             "acc %.2f %.2f %.2f gyr %.1f %.1f %.1f", x, y, z, gx, gy, gz);
    ui_refresh_item_locked(ITEM_IMU);
}

void showMicLevels(int32_t left, int32_t right)
{
    std::lock_guard<std::mutex> lock(uiMutex);
    lv_bar_set_value(s_mic_bar_l, left, LV_ANIM_OFF);
    lv_bar_set_value(s_mic_bar_r, right, LV_ANIM_OFF);
    lv_label_set_text_fmt(s_mic_label, "MIC  L:%ld  R:%ld", (long)left, (long)right);
}

void showDisconnect()
{
    std::lock_guard<std::mutex> lock(uiMutex);
    lv_label_set_text(s_log_label, "USB HOST  disconnected, last result kept");
}

void printSummary()
{
    std::lock_guard<std::mutex> lock(uiMutex);
    int pass, fail, manual, skip, running, pending;
    ui_count_states(&pass, &fail, &manual, &skip, &running, &pending);
    Serial.printf("SUMMARY pass=%d fail=%d manual=%d skip=%d\n", pass, fail, manual, skip);
    for (const auto &item : s_items) {
        Serial.printf("SUMMARY %-8s %-7s %s\n", item.name, state_text(item.state), item.detail);
    }
}
