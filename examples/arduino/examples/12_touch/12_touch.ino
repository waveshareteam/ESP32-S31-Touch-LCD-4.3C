// Touch the onboard GT911 screen to leave colored marks. Coordinates print at 115200 baud.
#include <S31Board.h>

void setup() {
    Serial.begin(115200);
    s31::wakeTouch();
    s31::require(s31::beginBus() && s31::beginDisplay(), "touch display");
    for (int i = 0; i < 2; ++i) {
        memset(s31::backBuffer(), 0, s31::width * s31::height * 2);
        s31::require(s31::present(), "clear screen");
    }
}

void loop() {
    uint16_t x, y;
    if (s31::readTouch(x, y)) {
        uint16_t color = 0x07e0 ^ (x << 6) ^ y;
        for (int buffer = 0; buffer < 2; ++buffer) {
            for (int row = max(0, int(y) - 4); row <= min(s31::height - 1, int(y) + 4); ++row) {
                for (int col = max(0, int(x) - 4); col <= min(s31::width - 1, int(x) + 4); ++col) {
                    s31::backBuffer()[row * s31::width + col] = color;
                }
            }
            s31::require(s31::present(), "touch marker");
        }
        Serial.printf("x=%u y=%u\n", x, y);
    }
    delay(10);
}
