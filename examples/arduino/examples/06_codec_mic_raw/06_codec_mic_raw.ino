// Speak near either microphone. The monitor shows stereo 48 kHz PCM samples at 115200 baud.
#include <S31Board.h>

int16_t samples[256 * 2];

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginBus() && s31::beginAudio(48000, true), "stereo microphones");
}

void loop() {
    static uint32_t lastPrintMs;
    size_t frames = s31::readAudio(samples, 256);
    if (millis() - lastPrintMs >= 200) {
        if (frames) {
            Serial.printf("PCM L=%d R=%d (%u frames)\n", samples[0], samples[1], unsigned(frames));
        } else {
            Serial.println("No microphone samples");
        }
        lastPrintMs = millis();
    }
}
