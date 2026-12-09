/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Unlicense OR CC0-1.0
 */

#include "AudioChecks.h"
#include "Dashboard.h"
#include <S31Board.h>
#include <S31MicLevels.h>

#define MIC_SAMPLE_RATE            48000
#define MIC_CHANNELS               2
#define MIC_FRAME_SAMPLES          256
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
    static uint32_t lastRefreshMs, lastLogMs;
    static bool receiving = true;
    static bool atRail = false;
    int16_t samples[MIC_FRAME_SAMPLES * MIC_CHANNELS];
    const size_t frames = s31::readAudio(samples, MIC_FRAME_SAMPLES);
    const bool complete = frames == MIC_FRAME_SAMPLES;
    const s31::MicLevel left = s31::measureMicLevel(samples, frames, 0);
    const s31::MicLevel right = s31::measureMicLevel(samples, frames, 1);
    const bool clipped = complete && (left.clipped == frames || right.clipped == frames);
    if (complete != receiving || clipped != atRail) {
        if (!complete) {
            setResult(ITEM_MIC, TEST_FAIL, "short I2S read");
        } else {
            setResult(ITEM_MIC, TEST_MANUAL, clipped ? "PCM at full scale" : "speak and watch level");
        }
        receiving = complete;
        atRail = clipped;
    }
    uint32_t now = millis();
    if (now - lastRefreshMs >= 100) {
        showMicLevels(complete ? left.activity : 0, complete ? right.activity : 0);
        lastRefreshMs = now;
    }
    if (now - lastLogMs >= 500) {
        Serial.printf("MIC activity L/R=%lu/%lu range L=[%d,%d] R=[%d,%d] "
                      "clipped L/R=%u/%u (%u frames)\n",
                      (unsigned long)left.activity, (unsigned long)right.activity,
                      left.minimum, left.maximum, right.minimum, right.maximum,
                      unsigned(left.clipped), unsigned(right.clipped), unsigned(frames));
        lastLogMs = now;
    }
}
