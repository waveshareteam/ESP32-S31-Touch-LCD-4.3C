#pragma once

#include <stdint.h>

typedef enum {
    TEST_PENDING,
    TEST_RUNNING,
    TEST_PASS,
    TEST_FAIL,
    TEST_MANUAL,
    TEST_SKIP,
} test_state_t;

typedef enum {
    ITEM_WIFI,
    ITEM_RTC,
    ITEM_IMU,
    ITEM_BQ27220,
    ITEM_TF_CARD,
    ITEM_RS485,
    ITEM_CANFD,
    ITEM_LCD,
    ITEM_TOUCH,
    ITEM_MIC,
    ITEM_SPEAKER,
    ITEM_USB_HOST,
    ITEM_COUNT,
} test_item_id_t;

/* The Arduino loop services LVGL while board checks run on a worker task. */
bool beginDashboard();
void serviceDashboard();
void setResult(test_item_id_t id, test_state_t state, const char *format, ...) __attribute__((format(printf, 3, 4)));
void showMotion(float x, float y, float z, float gx, float gy, float gz);
void showMicLevels(int32_t left, int32_t right);
void showDisconnect();
void printSummary();
