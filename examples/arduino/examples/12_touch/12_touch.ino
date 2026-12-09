// Draw with up to five fingers. Touch the cyan block to clear the page.
#include <S31Board.h>
#include <algorithm>

constexpr int clearLeft = s31::width - 12 - 96;
constexpr int clearTop = 12;
constexpr int clearRight = clearLeft + 96;
constexpr int clearBottom = clearTop + 64;
constexpr uint16_t colors[] = {0xf800, 0x07e0, 0x001f, 0xfd20, 0xf81f};

void fillRect(uint16_t *frame, int left, int top, int right, int bottom, uint16_t color) {
    for (int y = top; y < bottom; ++y) {
        std::fill(frame + y * s31::width + left, frame + y * s31::width + right, color);
    }
}

void drawPage(uint16_t *frame) {
    std::fill_n(frame, s31::width * s31::height, uint16_t(0xdefb));
    fillRect(frame, clearLeft, clearTop, clearRight, clearBottom, 0x001f);
    fillRect(frame, clearLeft + 4, clearTop + 4, clearRight - 4, clearBottom - 4, 0x07ff);
}

void drawPoints(uint16_t *frame, const s31::TouchPoint *points, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        int x = points[i].x, y = points[i].y;
        fillRect(frame, std::max(0, x - 5), std::max(0, y - 5),
                 std::min(s31::width, x + 6), std::min(s31::height, y + 6), colors[i]);
    }
}

void setup() {
    Serial.begin(115200);
    s31::wakeTouch();
    s31::require(s31::beginBus() && s31::beginDisplay(60), "touch display");
    drawPage(s31::backBuffer());
    s31::require(s31::present(), "touch page");
    drawPage(s31::backBuffer());
}

void loop() {
    static uint32_t marks;
    s31::TouchPoint points[s31::maxTouchPoints];
    size_t count = s31::readTouchPoints(points);
    if (count) {
        bool clear = false;
        for (size_t i = 0; i < count; ++i) {
            if (points[i].x >= clearLeft && points[i].x < clearRight &&
                points[i].y >= clearTop && points[i].y < clearBottom) {
                clear = true;
                break;
            }
        }
        // Mirror the drawing on the released buffer so the next frame retains the trail.
        if (clear) {
            drawPage(s31::backBuffer());
            s31::require(s31::present(), "clear screen");
            drawPage(s31::backBuffer());
            Serial.println("clear screen");
        } else {
            drawPoints(s31::backBuffer(), points, count);
            s31::require(s31::present(), "touch marks");
            drawPoints(s31::backBuffer(), points, count);
            for (size_t i = 0; i < count; ++i) {
                Serial.printf("touch=%lu point=%u x=%u y=%u strength=%u\n", (unsigned long)marks++,
                              (unsigned)i, points[i].x, points[i].y, points[i].strength);
            }
        }
    }
    delay(30);
}
