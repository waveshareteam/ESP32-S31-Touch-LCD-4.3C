// Attach a half-duplex RS485 peer to A/B and common ground. Both ports use 115200 8N1.
#include <S31Board.h>

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginRs485(), "RS485");
}

void loop() {
    static uint32_t lastSendMs, counter;
    if (millis() - lastSendMs >= 1000) {
        Serial1.printf("RS485 %lu\r\n", (unsigned long)counter++);
        lastSendMs = millis();
    }
    while (Serial1.available()) {
        Serial.write(Serial1.read());
    }
    delay(1);
}
