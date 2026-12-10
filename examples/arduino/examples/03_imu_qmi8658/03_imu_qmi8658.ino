// Move the board and watch acceleration, rotation and temperature at 115200 baud.
#include <S31Board.h>

void setup() {
    Serial.begin(115200);
    uint8_t revision;
    s31::require(s31::beginBus() && s31::beginMotion(revision), "QMI8658");
    Serial.printf("WHO_AM_I=0x05 revision=%u\n", revision);
}

void loop() {
    s31::Motion sample;
    if (s31::readMotion(sample)) {
        Serial.printf("%.2f C  acc[g] %.3f %.3f %.3f  gyro[deg/s] %.2f %.2f %.2f  INT=%02x status=%02x\n",
                      sample.temperatureC, sample.accelG[0], sample.accelG[1], sample.accelG[2],
                      sample.gyroDps[0], sample.gyroDps[1], sample.gyroDps[2],
                      sample.interruptStatus, sample.status);
    }
    delay(100);
}
