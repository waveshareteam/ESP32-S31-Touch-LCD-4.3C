/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Unlicense OR CC0-1.0
 */

#include "AudioChecks.h"
#include "Dashboard.h"
#include <S31Board.h>

#define MIC_SAMPLE_RATE            48000
#define MIC_CHANNELS               2
#define MIC_FRAME_SAMPLES          256
#define MIC_GATE_OPEN_LEVEL        320
#define MIC_GATE_CLOSE_LEVEL       192
#define MIC_LEVEL_GAIN             8
#define MIC_LEVEL_MAX              32767
#define MIC_LEVEL_RELEASE_DIVISOR  8
#define MIC_LEVEL_RELEASE_FLOOR    64
#define SPEAKER_TONE_MS            2000
#define SPEAKER_TONE_HZ            1000
#define SPEAKER_TONE_FADE_MS       50
#define SPEAKER_TONE_AMPLITUDE     10000
#define SPEAKER_TONE_FRAME_SAMPLES 240
#define SPEAKER_TONE_TOTAL_SAMPLES (MIC_SAMPLE_RATE * SPEAKER_TONE_MS / 1000)
#define SPEAKER_TONE_FADE_SAMPLES  (MIC_SAMPLE_RATE * SPEAKER_TONE_FADE_MS / 1000)
#define SPEAKER_SINE_LUT_SIZE      (MIC_SAMPLE_RATE / SPEAKER_TONE_HZ)

static const int16_t s_sine_lut[SPEAKER_SINE_LUT_SIZE] = {
    0, 4277, 8481, 12539, 16384, 19947, 23170, 25996,
    28377, 30273, 31650, 32487, 32767, 32487, 31650, 30273,
    28377, 25996, 23170, 19947, 16384, 12539, 8481, 4277,
    0, -4277, -8481, -12539, -16384, -19947, -23170, -25996,
    -28377, -30273, -31650, -32487, -32767, -32487, -31650, -30273,
    -28377, -25996, -23170, -19947, -16384, -12539, -8481, -4277,
};

typedef struct {
    bool gate_open;
    int32_t level;
} mic_meter_state_t;

static int32_t mic_frame_activity(const int16_t *samples, int channel)
{
    int32_t sum = 0;
    for (int i = 0; i < MIC_FRAME_SAMPLES; i++) {
        sum += samples[i * MIC_CHANNELS + channel];
    }
    int32_t mean = sum / MIC_FRAME_SAMPLES;

    uint32_t deviation_sum = 0;
    for (int i = 0; i < MIC_FRAME_SAMPLES; i++) {
        int32_t delta = (int32_t)samples[i * MIC_CHANNELS + channel] - mean;
        deviation_sum += (uint32_t)(delta < 0 ? -delta : delta);
    }
    return (int32_t)(deviation_sum / MIC_FRAME_SAMPLES);
}

static int32_t mic_meter_update(mic_meter_state_t *meter, int32_t activity)
{
    if (!meter->gate_open) {
        if (activity < MIC_GATE_OPEN_LEVEL) {
            meter->level = 0;
            return 0;
        }
        meter->gate_open = true;
    } else if (activity <= MIC_GATE_CLOSE_LEVEL) {
        meter->gate_open = false;
        meter->level = 0;
        return 0;
    }

    int32_t target = activity >= MIC_GATE_OPEN_LEVEL
                         ? (activity - MIC_GATE_CLOSE_LEVEL) * MIC_LEVEL_GAIN
                         : 0;
    if (target > MIC_LEVEL_MAX) {
        target = MIC_LEVEL_MAX;
    }
    if (target >= meter->level) {
        meter->level = target;
    } else {
        int32_t drop = (meter->level - target + MIC_LEVEL_RELEASE_DIVISOR - 1) /
                       MIC_LEVEL_RELEASE_DIVISOR;
        meter->level -= drop;
    }
    if (target == 0 && meter->level <= MIC_LEVEL_RELEASE_FLOOR) {
        meter->gate_open = false;
        meter->level = 0;
    }
    return meter->level;
}

static int16_t speaker_tone_sample(uint32_t sample_index)
{
    uint32_t gain_q15 = INT16_MAX;
    if (sample_index < SPEAKER_TONE_FADE_SAMPLES) {
        gain_q15 = sample_index * INT16_MAX / SPEAKER_TONE_FADE_SAMPLES;
    } else {
        uint32_t samples_remaining = SPEAKER_TONE_TOTAL_SAMPLES - sample_index - 1;
        if (samples_remaining < SPEAKER_TONE_FADE_SAMPLES) {
            gain_q15 = samples_remaining * INT16_MAX / SPEAKER_TONE_FADE_SAMPLES;
        }
    }

    int32_t sample = (int32_t)s_sine_lut[sample_index % SPEAKER_SINE_LUT_SIZE] *
                     SPEAKER_TONE_AMPLITUDE / INT16_MAX;
    return (int16_t)(sample * (int32_t)gain_q15 / INT16_MAX);
}

static bool playTestTone()
{
    int16_t samples[SPEAKER_TONE_FRAME_SAMPLES * MIC_CHANNELS];
    for (uint32_t offset = 0; offset < SPEAKER_TONE_TOTAL_SAMPLES; offset += SPEAKER_TONE_FRAME_SAMPLES) {
        for (size_t i = 0; i < SPEAKER_TONE_FRAME_SAMPLES; ++i) {
            samples[2 * i] = samples[2 * i + 1] = speaker_tone_sample(offset + i);
        }
        if (!s31::writeAudio(samples, SPEAKER_TONE_FRAME_SAMPLES)) {
            return false;
        }
    }
    // Allow the final DMA buffers to play before muting the amplifier.
    delay(50);
    return true;
}

bool checkAudio(bool playTone)
{
    if (playTone) {
        setResult(ITEM_SPEAKER, TEST_RUNNING, "playing 1 kHz tone");
        bool sent = s31::beginAudio(MIC_SAMPLE_RATE, false) && playTestTone();
        s31::endAudio();
        setResult(ITEM_SPEAKER, sent ? TEST_MANUAL : TEST_FAIL, sent ? "tone sent, listen" : "playback failed");
    } else {
        setResult(ITEM_SPEAKER, TEST_SKIP, "tone disabled");
    }
    bool ready = s31::beginMicrophones();
    setResult(ITEM_MIC, ready ? TEST_MANUAL : TEST_FAIL, ready ? "speak and watch level" : "mic codec init failed");
    return ready;
}

void pollMicrophones()
{
    static mic_meter_state_t meters[2] = {};
    static uint32_t lastRefreshMs, lastLogMs;
    static bool receiving = true;
    int16_t samples[MIC_FRAME_SAMPLES * MIC_CHANNELS];
    bool complete = s31::readAudio(samples, MIC_FRAME_SAMPLES) == MIC_FRAME_SAMPLES;
    if (complete != receiving) {
        setResult(ITEM_MIC, complete ? TEST_MANUAL : TEST_FAIL, complete ? "speak and watch level" : "short I2S read");
        receiving = complete;
    }
    for (int channel = 0; channel < MIC_CHANNELS; ++channel) {
        mic_meter_update(&meters[channel], complete ? mic_frame_activity(samples, channel) : 0);
    }
    uint32_t now = millis();
    if (now - lastRefreshMs >= 100) {
        showMicLevels(meters[0].level, meters[1].level);
        lastRefreshMs = now;
    }
    if (now - lastLogMs >= 500) {
        Serial.printf("MIC activity L/R: %ld / %ld\n", (long)meters[0].level, (long)meters[1].level);
        lastLogMs = now;
    }
}
