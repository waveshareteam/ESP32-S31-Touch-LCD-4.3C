#include "BridgeTest.h"
#include <S31Board.h>
#include "esp_random.h"

const char *testBridge() {
    s31::CanFrame tx = {0x123, 64, {}};
    uint8_t serialFrame[69] = {0x2f, 0, 0, 1, 0x23};
    esp_fill_random(tx.data, sizeof(tx.data));
    memcpy(serialFrame + 5, tx.data, sizeof(tx.data));
    while (Serial1.available()) {
        Serial1.read();
    }
    if (!s31::sendCan(tx)) {
        return "CAN transmit failed";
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
        return "CAN to RS485: no matching 69-byte frame";
    }

    // A fresh payload distinguishes the return trip from local echo.
    esp_fill_random(serialFrame + 5, 64);
    if (Serial1.write(serialFrame, sizeof(serialFrame)) != sizeof(serialFrame)) {
        return "RS485 transmit failed";
    }
    Serial1.flush();
    s31::CanFrame rx;
    startMs = millis();
    while (millis() - startMs < 2000) {
        if (s31::readCan(rx) && rx.id == tx.id && rx.length == 64 && !memcmp(rx.data, serialFrame + 5, 64)) {
            return "PASS both directions";
        }
        delay(1);
    }
    return "RS485 to CAN: no matching 64-byte payload";
}
