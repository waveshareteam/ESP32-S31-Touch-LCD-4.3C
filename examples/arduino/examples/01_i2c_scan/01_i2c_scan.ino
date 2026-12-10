// ESP32-S31-Touch-LCD-4.3C: wake the onboard GT911 and list I2C addresses at 115200 baud.
#include <Wire.h>
#include <S31Board.h>

void setup() {
    Serial.begin(115200);
    s31::wakeTouch();
    s31::require(s31::beginBus(), "I2C");
}

void loop() {
    unsigned found = 0;
    for (uint8_t address = 8; address <= 0x77; ++address) {
        Wire.beginTransmission(address);
        uint8_t error = Wire.endTransmission();
        if (error == 0) {
            Serial.printf("Device at 0x%02X\n", address);
            ++found;
        } else if (error != 2) {
            Serial.printf("Address 0x%02X: bus error %u\n", address, error);
        }
    }
    Serial.printf("%u device(s)\n", found);
    delay(3000);
}
