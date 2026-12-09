// Cycle through the eight RGB565 panel test patterns on the onboard 800 x 480 LCD.
#include <S31Board.h>

static uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue)
{
    return (uint16_t)(((red & 0xf8) << 8) | ((green & 0xfc) << 3) | (blue >> 3));
}

static void drawPattern(uint16_t *frame, uint16_t width, uint16_t height, unsigned pattern)
{
    const uint16_t solid_colors[] = {0xffff, 0xf800, 0x07e0, 0x001f};
    const uint16_t bar_colors[] = {0xffff, 0xf800, 0x07e0, 0x001f, 0xffe0, 0xf81f, 0x07ff, 0x0000};
    for (uint32_t y = 0; y < height; y++) {
        for (uint32_t x = 0; x < width; x++) {
            uint16_t color;
            if (pattern < 4) {
                color = solid_colors[pattern];
            } else if (pattern == 4) {
                color = bar_colors[(x * 8U) / width];
            } else if (pattern == 5) {
                color = (((x / 40) + (y / 40)) & 1) ? 0xffff : 0x0000;
            } else if (pattern == 6) {
                color = rgb565((x * 255U) / (width - 1),
                               (y * 255U) / (height - 1),
                               ((x + y) * 255U) / (width + height - 2));
            } else {
                bool border = x < 6 || x >= width - 6 || y < 6 || y >= height - 6;
                bool cross = (x >= width / 2 - 3 && x < width / 2 + 3) ||
                             (y >= height / 2 - 3 && y < height / 2 + 3);
                color = border || cross ? 0x0000 : 0xffff;
            }
            frame[y * width + x] = color;
        }
    }
}

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginDisplay(0), "RGB LCD");
}

void loop() {
    static unsigned pattern;
    static bool firstFrame = true;
    drawPattern(s31::backBuffer(), s31::width, s31::height, pattern);
    s31::require(s31::present(), "LCD frame switch");
    if (firstFrame) {
        delay(50);
        s31::require(s31::setDisplayBrightness(60), "backlight");
        firstFrame = false;
    }
    pattern = (pattern + 1) % 8;
    delay(1000);
}
