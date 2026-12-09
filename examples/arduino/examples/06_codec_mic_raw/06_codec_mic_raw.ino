// Speak near either microphone. The monitor shows stereo 48 kHz PCM samples at 115200 baud.
#include <S31Board.h>
#include <S31MicLevels.h>

int16_t samples[256 * 2];

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginBus() && s31::beginMicrophones(), "stereo microphones");
}

void loop() {
    static uint32_t lastPrintMs;
    size_t frames = s31::readAudio(samples, 256);
    if (millis() - lastPrintMs >= 200) {
        if (frames) {
            const s31::MicLevel left = s31::measureMicLevel(samples, frames, 0);
            const s31::MicLevel right = s31::measureMicLevel(samples, frames, 1);
            Serial.printf("PCM L=%d R=%d (%u frames) range L=[%d,%d] R=[%d,%d] "
                          "activity L/R=%lu/%lu clipped L/R=%u/%u\n",
                          samples[0], samples[1], unsigned(frames), left.minimum, left.maximum,
                          right.minimum, right.maximum, (unsigned long)left.activity,
                          (unsigned long)right.activity, unsigned(left.clipped), unsigned(right.clipped));
        } else {
            Serial.println("No microphone samples");
        }
        lastPrintMs = millis();
    }
}
