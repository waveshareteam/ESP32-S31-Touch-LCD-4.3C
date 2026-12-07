// The onboard 800 x 480 RGB LCD cycles through color bars drawn in alternating PSRAM buffers.
#include <S31Board.h>

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginDisplay(), "RGB LCD");
}

void loop() {
    static unsigned phase;
    const uint16_t colors[] = {0xf800, 0x07e0, 0x001f, 0xffff, 0xffe0, 0xf81f, 0x07ff, 0};
    uint16_t *pixels = s31::backBuffer();
    for (int y = 0; y < s31::height; ++y) {
        for (int x = 0; x < s31::width; ++x) {
            *pixels++ = colors[(x / 100 + phase) % 8];
        }
    }
    s31::require(s31::present(), "LCD frame switch");
    ++phase;
    delay(1000);
}
