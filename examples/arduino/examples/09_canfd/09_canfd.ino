// Connect CAN-H/L and GND to a terminated CAN-FD peer configured for 500 kbit/s and 2 Mbit/s.
#include <S31Board.h>

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginCan(), "CAN-FD");
}

void loop() {
    static uint32_t lastSendMs, counter;
    if (millis() - lastSendMs >= 1000) {
        s31::CanFrame tx = {0x123, 16, {}};
        for (unsigned i = 0; i < tx.length; ++i) {
            tx.data[i] = uint8_t(counter + i);
        }
        Serial.println(s31::sendCan(tx) ? "Sent ID 123, 16 bytes" : "Transmit failed");
        ++counter;
        lastSendMs = millis();
    }
    s31::CanFrame rx;
    while (s31::readCan(rx)) {
        Serial.printf("RX %03lx", (unsigned long)rx.id);
        for (unsigned i = 0; i < rx.length; ++i) {
            Serial.printf(" %02x", rx.data[i]);
        }
        Serial.println();
    }
    delay(1);
}
