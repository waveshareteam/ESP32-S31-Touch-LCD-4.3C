// Connect a battery to power the gauge. Open the serial monitor at 115200 baud.
#include <S31Board.h>

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginBus(), "I2C");
}

void loop() {
    s31::Battery battery;
    if (s31::readBattery(battery)) {
        Serial.printf("%u mV  %d mA  %.1f C  capacity %u/%u mAh  charge %u%%  health %u%%\n",
                      battery.millivolts, battery.milliamps, battery.temperatureC, battery.remainingMah,
                      battery.fullMah, battery.chargePercent, battery.healthPercent);
    } else {
        Serial.println("Gauge unavailable. Check the battery connector.");
    }
    delay(2000);
}
