#pragma once

#include <stddef.h>
#include <stdint.h>

namespace s31 {
struct MicLevel {
    int16_t minimum, maximum;
    uint32_t activity;
    size_t clipped;
};

// Measure one channel of interleaved stereo PCM. Activity is the mean absolute
// deviation from the block mean, so a DC offset does not register as sound.
inline MicLevel measureMicLevel(const int16_t *samples, size_t frames, unsigned channel) {
    MicLevel level = {};
    if (!frames || channel > 1) {
        return level;
    }
    level.minimum = level.maximum = samples[channel];
    int64_t sum = 0;
    for (size_t i = 0; i < frames; ++i) {
        const int16_t sample = samples[2 * i + channel];
        if (sample < level.minimum) level.minimum = sample;
        if (sample > level.maximum) level.maximum = sample;
        if (sample == INT16_MIN || sample == INT16_MAX) ++level.clipped;
        sum += sample;
    }
    const int32_t mean = sum / static_cast<int64_t>(frames);
    uint64_t deviation = 0;
    for (size_t i = 0; i < frames; ++i) {
        const int32_t delta = samples[2 * i + channel] - mean;
        deviation += delta < 0 ? -delta : delta;
    }
    level.activity = deviation / frames;
    return level;
}
}
