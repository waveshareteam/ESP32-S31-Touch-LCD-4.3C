#include "BoardChecks.h"
#include "AudioChecks.h"
#include "BridgeTest.h"
#include "Dashboard.h"
#include <S31Board.h>
#include <S31Usb.h>
#include <SD_MMC.h>
#include <WiFi.h>
#include <Wire.h>

struct TestOptions {
    bool scanWifi, playSpeakerTone;
};

static void usbEvent(bool connected, esp_err_t status, const usb_device_desc_t *device, const char *speed) {
    if (!connected) {
        showDisconnect();
    } else if (status != ESP_OK || !device) {
        setResult(ITEM_USB_HOST, TEST_FAIL, "descriptor: %s", esp_err_to_name(status));
    } else {
        setResult(ITEM_USB_HOST, TEST_PASS, "VID:%04x PID:%04x CLS:%02x SPD:%s",
                  device->idVendor, device->idProduct, device->bDeviceClass, speed);
    }
}

static void checkWifi(bool enabled) {
    if (!enabled) {
        setResult(ITEM_WIFI, TEST_SKIP, "disabled by config");
        return;
    }
    setResult(ITEM_WIFI, TEST_RUNNING, "scanning");
    int count = WiFi.mode(WIFI_STA) ? WiFi.scanNetworks(false, true) : WIFI_SCAN_FAILED;
    if (count >= 0) {
        setResult(ITEM_WIFI, TEST_PASS, "scan ok, ap=%d", count);
    } else {
        setResult(ITEM_WIFI, TEST_FAIL, "scan failed (%d)", count);
    }
    WiFi.scanDelete();
    WiFi.mode(WIFI_OFF);
}

static void checkClock() {
    setResult(ITEM_RTC, TEST_RUNNING, "checking time and 1 Hz IRQ");
    s31::ClockTime before, after;
    if (!s31::beginClock() || !s31::readClock(before)) {
        setResult(ITEM_RTC, TEST_FAIL, "RTC init/read failed");
        return;
    }
    uint32_t start = s31::clockTicks();
    delay(1500);
    if (!s31::readClock(after) || before.second == after.second) {
        setResult(ITEM_RTC, TEST_FAIL, "clock read failed or stopped");
        return;
    }
    setResult(ITEM_RTC, TEST_PASS, "%04u-%02u-%02u %02u:%02u:%02u int=%lu gpio=%d",
              after.year, after.month, after.day, after.hour, after.minute, after.second,
              (unsigned long)(s31::clockTicks() - start), digitalRead(s31::rtcInt));
}

static bool checkMotion() {
    setResult(ITEM_IMU, TEST_RUNNING, "waiting for sample");
    uint8_t revision;
    if (!s31::beginMotion(revision)) {
        setResult(ITEM_IMU, TEST_FAIL, "QMI8658 init failed");
        return false;
    }
    s31::Motion sample;
    for (int i = 0; i < 20; ++i) {
        if (s31::readMotion(sample)) {
            const float *g = sample.accelG;
            float norm2 = g[0] * g[0] + g[1] * g[1] + g[2] * g[2];
            if (norm2 <= 0.01f || norm2 >= 10.0f) {
                setResult(ITEM_IMU, TEST_FAIL, "acceleration out of range");
                return false;
            }
            setResult(ITEM_IMU, TEST_PASS, "who=0x05 rev=0x%02x acc=%.2f %.2f %.2f", revision, g[0], g[1], g[2]);
            return true;
        }
        delay(50);
    }
    setResult(ITEM_IMU, TEST_FAIL, "sample timed out");
    return false;
}

static void checkBattery() {
    setResult(ITEM_BQ27220, TEST_RUNNING, "reading gauge");
    s31::Battery gauge;
    if (s31::readBattery(gauge)) {
        setResult(ITEM_BQ27220, TEST_PASS, "%umV %dmA soc=%u%% soh=%u%%", gauge.millivolts,
                  gauge.milliamps, gauge.chargePercent, gauge.healthPercent);
    } else {
        setResult(ITEM_BQ27220, TEST_FAIL, "gauge read failed");
    }
}

static void checkCard() {
    setResult(ITEM_TF_CARD, TEST_RUNNING, "writing test file");
    if (!s31::beginCard()) {
        setResult(ITEM_TF_CARD, TEST_FAIL, "mount failed");
        return;
    }
    constexpr char path[] = "/s31_comprehensive_test.txt";
    constexpr char payload[] = "ESP32-S31 comprehensive TF card test OK\n";
    File file = SD_MMC.open(path, FILE_WRITE);
    bool written = file && file.print(payload) == sizeof(payload) - 1;
    file.close();
    file = SD_MMC.open(path);
    char data[sizeof(payload)] = {};
    bool match = written && file && file.size() == sizeof(payload) - 1 &&
                 file.readBytes(data, sizeof(payload) - 1) == sizeof(payload) - 1 && strcmp(data, payload) == 0;
    file.close();
    SD_MMC.end();
    setResult(ITEM_TF_CARD, match ? TEST_PASS : TEST_FAIL, match ? "read/write ok" : "read/write failed");
}

static void runChecks(void *arg) {
    const TestOptions options = *static_cast<const TestOptions *>(arg);
    setResult(ITEM_USB_HOST, TEST_RUNNING, "plug USB device");
    esp_err_t usb = beginUsbMonitorWithCallback(usbEvent);
    if (usb != ESP_OK) {
        setResult(ITEM_USB_HOST, TEST_FAIL, "%s", esp_err_to_name(usb));
    }
    checkWifi(options.scanWifi);
    checkClock();
    bool haveMotion = checkMotion();
    checkBattery();
    checkCard();
    testBridge();
    bool haveMic = checkAudio(options.playSpeakerTone);
    printSummary();

    uint32_t lastMotionMs = 0;
    while (true) {
        if (haveMotion && millis() - lastMotionMs >= 300) {
            s31::Motion sample;
            if (s31::readMotion(sample)) {
                showMotion(sample.accelG[0], sample.accelG[1], sample.accelG[2],
                           sample.gyroDps[0], sample.gyroDps[1], sample.gyroDps[2]);
            }
            lastMotionMs = millis();
        }
        if (haveMic) {
            pollMicrophones();
        }
        delay(20);
    }
}

bool startBoardChecks(bool scanWifi, bool playSpeakerTone) {
    setResult(ITEM_LCD, TEST_MANUAL, "check LVGL dashboard");
    Wire.beginTransmission(0x5d);
    bool touchReady = Wire.endTransmission() == 0;
    setResult(ITEM_TOUCH, touchReady ? TEST_MANUAL : TEST_FAIL, touchReady ? "tap screen" : "touch init failed");
    setResult(ITEM_MIC, TEST_MANUAL, "audio task pending");
    setResult(ITEM_SPEAKER, TEST_MANUAL, "tone pending");
    static const TestOptions options = {scanWifi, playSpeakerTone};
    return xTaskCreate(runChecks, "board_checks", 8192, (void *)&options, 2, nullptr) == pdPASS;
}
