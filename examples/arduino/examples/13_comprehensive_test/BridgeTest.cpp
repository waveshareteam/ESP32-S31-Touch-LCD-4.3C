#include "BridgeTest.h"
#include "Dashboard.h"
#include <S31Board.h>
#include "esp_random.h"

static void bridgeFailed(const char *can, const char *rs485) {
    setResult(ITEM_CANFD, TEST_FAIL, "%s", can);
    setResult(ITEM_RS485, TEST_FAIL, "%s", rs485);
}

void testBridge() {
    setResult(ITEM_CANFD, TEST_RUNNING, "64B bridge tx first");
    setResult(ITEM_RS485, TEST_RUNNING, "64B bridge rx first");
    if (!s31::beginCan()) {
        bridgeFailed("init failed", "CANFD init failed");
        return;
    }
    if (!s31::beginRs485()) {
        bridgeFailed("RS485 init failed", "init failed");
        return;
    }
    s31::CanFrame tx = {0x123, 64, {}};
    uint8_t serialFrame[69] = {0x2f, 0, 0, 1, 0x23};
    esp_fill_random(tx.data, sizeof(tx.data));
    memcpy(serialFrame + 5, tx.data, sizeof(tx.data));
    while (Serial1.available()) {
        Serial1.read();
    }
    setResult(ITEM_CANFD, TEST_RUNNING, "tx id=0x123 64B");
    setResult(ITEM_RS485, TEST_RUNNING, "wait frame 69B");
    if (!s31::sendCan(tx, false)) {
        bridgeFailed("send failed", "CANFD send failed");
        return;
    }
    uint8_t window[69];
    size_t used = 0;
    bool matched = false;
    uint32_t startMs = millis();
    while (millis() - startMs < 2000 && !matched) {
        if (Serial1.available()) {
            if (used == sizeof(window)) {
                memmove(window, window + 1, --used);
            }
            window[used++] = Serial1.read();
            matched = used == sizeof(window) && !memcmp(window, serialFrame, used);
        } else {
            delay(1);
        }
    }
    if (!matched) {
        bridgeFailed("sent, RS485 timeout", "no matched 69B frame");
        return;
    }

    // A fresh payload distinguishes the return trip from local echo.
    esp_fill_random(serialFrame + 5, 64);
    setResult(ITEM_RS485, TEST_RUNNING, "return frame 69B");
    setResult(ITEM_CANFD, TEST_RUNNING, "wait RS485 64B");
    if (Serial1.write(serialFrame, sizeof(serialFrame)) != sizeof(serialFrame)) {
        bridgeFailed("RS485 return failed", "return failed");
        return;
    }
    Serial1.flush();
    s31::CanFrame rx;
    startMs = millis();
    while (millis() - startMs < 2000) {
        if (s31::readCan(rx) && rx.id == tx.id && rx.length == 64 && !memcmp(rx.data, serialFrame + 5, 64)) {
            setResult(ITEM_RS485, TEST_PASS, "bridge ok data=64B");
            setResult(ITEM_CANFD, TEST_PASS, "bridge ok rx id=0x%lx len=%u", (unsigned long)rx.id, rx.length);
            return;
        }
        delay(1);
    }
    bridgeFailed("no matched 64B frame", "returned, CANFD timeout");
}
