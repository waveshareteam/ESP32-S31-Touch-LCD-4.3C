// Board dashboard: connect a battery, FAT TF card, speaker, USB device and RS485/CAN-FD converter.
#include <WiFi.h>
#include <SD_MMC.h>
#include <S31Board.h>
#include <S31Lvgl.h>
#include <S31Usb.h>
#include "BridgeTest.h"

lv_obj_t *readings, *communications, *audioStatus;
bool haveClock, haveMotion, haveAudio, haveBridge, haveUsb;
bool playTone = true;
int networks = WIFI_SCAN_RUNNING;
const char *bridgeResult = "Running";

void requestTone(lv_event_t *) {
    playTone = true;
}

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginLvgl(), "dashboard display");
    lv_obj_t *screen = lv_screen_active();
    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "ESP32-S31 peripheral test");
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 24, 18);
    readings = lv_label_create(screen);
    lv_obj_align(readings, LV_ALIGN_TOP_LEFT, 24, 62);
    communications = lv_label_create(screen);
    lv_obj_align(communications, LV_ALIGN_TOP_LEFT, 24, 184);
    audioStatus = lv_label_create(screen);
    lv_obj_align(audioStatus, LV_ALIGN_TOP_LEFT, 24, 290);
    lv_obj_t *button = lv_button_create(screen);
    lv_obj_align(button, LV_ALIGN_BOTTOM_LEFT, 24, -24);
    lv_obj_t *caption = lv_label_create(button);
    lv_label_set_text(caption, "Touch / play speaker tone");
    lv_obj_add_event_cb(button, requestTone, LV_EVENT_CLICKED, nullptr);
    lv_label_set_text(readings, "Initializing peripherals...");
    lv_timer_handler();

    uint8_t revision;
    haveClock = s31::beginClock();
    haveMotion = s31::beginMotion(revision);
    haveAudio = s31::beginAudio(48000, true);
    haveUsb = beginUsbMonitor() == ESP_OK;
    haveBridge = s31::beginRs485() && s31::beginCan();
    bool card = s31::beginCard();
    if (card) {
        File file = SD_MMC.open("/s31-check.txt", FILE_WRITE);
        card = file && file.print("S31") == 3;
        file.close();
        file = SD_MMC.open("/s31-check.txt");
        card = card && file && file.readString() == "S31";
    }
    Serial.printf("TF readback: %s\n", card ? "PASS" : "FAIL");
    lv_label_set_text_fmt(title, "ESP32-S31 peripheral test     TF readback: %s", card ? "PASS" : "FAIL");
    WiFi.mode(WIFI_STA);
    networks = WiFi.scanNetworks(true);
    bridgeResult = haveBridge ? testBridge() : "Initialization failed";
    Serial.printf("RS485 / CAN-FD: %s\n", bridgeResult);
}

void updateReadings() {
    s31::ClockTime clock;
    s31::Motion motion;
    s31::Battery battery;
    char rtc[64] = "Unavailable", imu[80] = "No sample", gauge[64] = "Connect battery";
    if (haveClock && s31::readClock(clock)) {
        snprintf(rtc, sizeof(rtc), "%02u:%02u:%02u   IRQ %lu", clock.hour, clock.minute, clock.second,
                 (unsigned long)s31::clockTicks());
    }
    if (haveMotion && s31::readMotion(motion)) {
        snprintf(imu, sizeof(imu), "%.2f / %.2f / %.2f g", motion.accelG[0], motion.accelG[1], motion.accelG[2]);
    }
    if (s31::readBattery(battery)) {
        snprintf(gauge, sizeof(gauge), "%u mV  %u%%", battery.millivolts, battery.chargePercent);
    }
    lv_label_set_text_fmt(readings, "RTC       %s\nIMU       %s\nBattery   %s", rtc, imu, gauge);
    if (networks == WIFI_SCAN_RUNNING) {
        networks = WiFi.scanComplete();
    }
    char wifi[32];
    snprintf(wifi, sizeof(wifi), "%d networks", networks);
    lv_label_set_text_fmt(communications, "RS485 / CAN-FD   %s\nUSB Host   %s (%u enumerated)\nWi-Fi   %s",
                          bridgeResult, haveUsb ? "Ready" : "Failed", usbDevicesSeen(),
                          networks >= 0 ? wifi : (networks == WIFI_SCAN_RUNNING ? "Scanning" : "Failed"));
}

void updateAudio() {
    if (!haveAudio) {
        lv_label_set_text(audioStatus, "Audio initialization failed");
        return;
    }
    static uint32_t toneFrames;
    if (playTone) {
        toneFrames = 12000;
        playTone = false;
    }
    int16_t samples[256 * 2];
    size_t frames = s31::readAudio(samples, 256);
    int peak[2] = {};
    for (size_t i = 0; i < frames; ++i) {
        for (int channel = 0; channel < 2; ++channel) {
            peak[channel] = max(peak[channel], abs(int(samples[2 * i + channel])));
        }
    }
    if (toneFrames) {
        size_t count = min(uint32_t(256), toneFrames);
        for (size_t i = 0; i < count; ++i) {
            int16_t value = int16_t(4000 * sinf(2 * PI * (12000 - toneFrames + i) / 48.0f));
            samples[i * 2] = samples[i * 2 + 1] = value;
        }
        if (!s31::writeAudio(samples, count)) {
            Serial.println("Speaker write failed");
        }
        toneFrames -= count;
    }
    static uint32_t lastMs;
    if (millis() - lastMs >= 250) {
        lv_label_set_text_fmt(audioStatus, "Dual microphones    L %d    R %d", peak[0], peak[1]);
        Serial.printf("MIC peak L/R: %d / %d\n", peak[0], peak[1]);
        lastMs = millis();
    }
}

void loop() {
    static uint32_t lastReadMs;
    if (millis() - lastReadMs >= 500) {
        updateReadings();
        lastReadMs = millis();
    }
    updateAudio();
    lv_timer_handler();
    delay(2);
}
