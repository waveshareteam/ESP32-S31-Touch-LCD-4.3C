// Read the onboard RTC calendar and 1 Hz interrupt counter at 115200 baud.
#include <S31Board.h>

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginBus() && s31::beginClock(), "PCF85063ATL");
}

void loop() {
    s31::ClockTime time;
    if (s31::readClock(time)) {
        Serial.printf("%04u-%02u-%02u %02u:%02u:%02u  INT=%lu\n",
                      time.year, time.month, time.day, time.hour, time.minute, time.second,
                      (unsigned long)s31::clockTicks());
    } else {
        Serial.println("RTC read failed");
    }
    delay(1000);
}
