// Copy a 16-bit PCM WAV to the TF root and attach a speaker. The selected track repeats.
#include <S31Board.h>
#include <SD_MMC.h>

struct WavFormat {
    uint16_t encoding, channels;
    uint32_t rate, byteRate;
    uint16_t alignment, bits;
};
static_assert(sizeof(WavFormat) == 16);
File track;
WavFormat format;
uint32_t audioStart, audioBytes;

bool findAudio(File &file) {
    char riff[12];
    if (file.read((uint8_t *)riff, 12) != 12 || memcmp(riff, "RIFF", 4) || memcmp(riff + 8, "WAVE", 4)) {
        return false;
    }
    while (file.available() >= 8) {
        char id[4];
        uint32_t bytes;
        if (file.read((uint8_t *)id, 4) != 4 || file.read((uint8_t *)&bytes, 4) != 4) {
            return false;
        }
        uint32_t start = file.position();
        if (bytes > file.size() - start) {
            return false;
        }
        if (!memcmp(id, "fmt ", 4)) {
            if (bytes < sizeof(format) || file.read((uint8_t *)&format, sizeof(format)) != sizeof(format)) {
                return false;
            }
        } else if (!memcmp(id, "data", 4)) {
            audioStart = start;
            audioBytes = bytes;
            return format.encoding == 1 && format.bits == 16 &&
                   (format.channels == 1 || format.channels == 2) && format.rate > 0 &&
                   format.alignment == format.channels * 2 && bytes > 0 && bytes % format.alignment == 0;
        }
        if (!file.seek(start + bytes + (bytes & 1))) {
            return false;
        }
    }
    return false;
}

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginBus() && s31::beginCard(), "TF card");
    track = SD_MMC.open("/test.wav");
    if (!track) {
        File root = SD_MMC.open("/");
        for (File entry = root.openNextFile(); entry; entry = root.openNextFile()) {
            String name(entry.name());
            name.toLowerCase();
            if (!entry.isDirectory() && name.endsWith(".wav")) {
                track = SD_MMC.open(entry.path());
                break;
            }
        }
    }
    s31::require(track && findAudio(track), "16-bit mono/stereo PCM WAV");
    Serial.printf("%s: %lu Hz, %u channel(s)\n", track.name(), (unsigned long)format.rate, format.channels);
    s31::require(s31::beginAudio(format.rate, false), "ES8389 playback clock (8/16/44.1/48/96 kHz)");
}

void loop() {
    int16_t samples[256 * 2];
    s31::require(track.seek(audioStart), "rewind WAV");
    uint32_t remaining = audioBytes;
    while (remaining) {
        size_t bytes = min(remaining, uint32_t(256 * format.alignment));
        s31::require(track.read((uint8_t *)samples, bytes) == bytes, "read WAV");
        size_t frames = bytes / format.alignment;
        if (format.channels == 1) {
            for (size_t i = frames; i > 0; --i) {
                int16_t mono = samples[i - 1];
                samples[2 * i - 2] = samples[2 * i - 1] = mono;
            }
        }
        s31::require(s31::writeAudio(samples, frames), "play PCM");
        remaining -= bytes;
    }
    delay(500);
}
