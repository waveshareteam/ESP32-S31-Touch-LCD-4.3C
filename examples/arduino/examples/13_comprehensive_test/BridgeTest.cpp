#include "BridgeTest.h"
#include "Dashboard.h"
#include <S31Board.h>
#include "esp_random.h"

static constexpr uint32_t converterId = 0x123;
static constexpr uint32_t receiveTimeoutMs = 2000;

static void testCanToRs485(const s31::CanFrame &probe) {
    setResult(ITEM_CANFD, TEST_RUNNING, "CAN -> RS485");
    for (int pending = Serial1.available(); pending > 0; --pending) {
        Serial1.read();
    }
    if (!s31::sendCan(probe, false)) {
        setResult(ITEM_CANFD, TEST_FAIL, "CAN TX failed");
        return;
    }

    size_t matched = 0;
    uint32_t startMs = millis();
    while (millis() - startMs < receiveTimeoutMs) {
        int value = Serial1.read();
        if (value < 0) {
            delay(1);
            continue;
        }
        if (matched == probe.length || value != probe.data[matched]) {
            setResult(ITEM_CANFD, TEST_FAIL, "RS485 mismatch at byte %u", (unsigned)matched);
            return;
        }
        ++matched;
    }
    setResult(ITEM_CANFD, matched == probe.length ? TEST_PASS : TEST_FAIL,
              "CAN -> RS485: %u/%uB", (unsigned)matched, (unsigned)probe.length);
}

static void testRs485ToCan(const s31::CanFrame &probe) {
    setResult(ITEM_RS485, TEST_RUNNING, "RS485 -> CAN");
    if (Serial1.write(probe.data, probe.length) != probe.length) {
        setResult(ITEM_RS485, TEST_FAIL, "RS485 TX failed");
        return;
    }
    Serial1.flush();

    size_t matched = 0;
    uint32_t startMs = millis();
    while (millis() - startMs < receiveTimeoutMs) {
        s31::CanFrame rx;
        if (!s31::readCan(rx)) {
            delay(1);
            continue;
        }
        if (rx.id != converterId) {
            continue;
        }
        // Transparent converters may split a serial write across several FD frames.
        if (rx.length > probe.length - matched || memcmp(rx.data, probe.data + matched, rx.length) != 0) {
            setResult(ITEM_RS485, TEST_FAIL, "CAN data mismatch after %uB", (unsigned)matched);
            return;
        }
        matched += rx.length;
    }
    setResult(ITEM_RS485, matched == probe.length ? TEST_PASS : TEST_FAIL,
              "RS485 -> CAN 0x%03lx: %u/%uB", (unsigned long)converterId,
              (unsigned)matched, (unsigned)probe.length);
}

void testBridge() {
    if (!s31::beginCan()) {
        setResult(ITEM_CANFD, TEST_FAIL, "CAN init failed");
        setResult(ITEM_RS485, TEST_FAIL, "CAN init failed");
        return;
    }
    if (!s31::beginRs485()) {
        setResult(ITEM_CANFD, TEST_FAIL, "RS485 init failed");
        setResult(ITEM_RS485, TEST_FAIL, "RS485 init failed");
        return;
    }

    s31::CanFrame probe = {converterId, 64, {}};
    esp_fill_random(probe.data, sizeof(probe.data));
    probe.data[0] = 0;
    testCanToRs485(probe);

    // Distinct bytes in the reverse direction rule out a delayed copy of the first probe.
    for (uint8_t &value : probe.data) {
        value = ~value;
    }
    testRs485ToCan(probe);
}
