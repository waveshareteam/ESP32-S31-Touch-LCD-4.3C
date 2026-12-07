#include "S31Board.h"
#include <ESP_I2S.h>
#include "codec/es8389_codec.h"

namespace s31 {
static I2SClass bus;
static audio_codec_ctrl_if_t control;
static const audio_codec_if_t *codec;

static bool controlReady(const audio_codec_ctrl_if_t *) {
    uint8_t id;
    return readRegister(0x10, 0xfd, &id, 1);
}

static int readCodec(const audio_codec_ctrl_if_t *, int reg, int, void *data, int length) {
    return readRegister(0x10, reg, data, length) ? 0 : -1;
}

static int writeCodec(const audio_codec_ctrl_if_t *, int reg, int, void *data, int length) {
    return length == 1 && writeRegister(0x10, reg, *static_cast<uint8_t *>(data)) ? 0 : -1;
}

bool beginAudio(uint32_t sampleRate, bool capture) {
    pinMode(ampEnable, OUTPUT);
    digitalWrite(ampEnable, LOW);
    bus.setPins(audioBclk, audioWs, audioOut, audioIn);
    if (!bus.begin(I2S_MODE_STD, sampleRate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
        return false;
    }
    control.is_open = controlReady;
    control.read_reg = readCodec;
    control.write_reg = writeCodec;
    es8389_codec_cfg_t cfg = {};
    cfg.ctrl_if = &control;
    cfg.pa_pin = -1;
    cfg.no_dac_ref = true;
    cfg.codec_mode = capture ? ESP_CODEC_DEV_WORK_MODE_BOTH : ESP_CODEC_DEV_WORK_MODE_DAC;
    codec = es8389_codec_new(&cfg);
    esp_codec_dev_sample_info_t format = {};
    format.sample_rate = sampleRate;
    format.channel = 2;
    format.bits_per_sample = 16;
    if (!codec || codec->set_fs(codec, &format) || codec->enable(codec, true) ||
        codec->set_vol(codec, -18.0f)) {
        return false;
    }
    if (capture) {
        // 1.536 MHz BCLK is the codec reference for two 16-bit slots at 48 kHz.
        const uint8_t clocks[][2] = {{5, 0x45}, {6, 0xa4}, {7, 0xd0}, {9, 0xd1}};
        if (sampleRate != 48000 || codec->set_mic_gain(codec, 18.0f)) {
            return false;
        }
        for (const auto &setting : clocks) {
            int value = 0;
            if (codec->set_reg(codec, setting[0], setting[1]) ||
                codec->get_reg(codec, setting[0], &value) || value != setting[1]) {
                return false;
            }
        }
    }
    digitalWrite(ampEnable, HIGH);
    return true;
}

size_t readAudio(int16_t *samples, size_t frames) {
    return bus.readBytes(reinterpret_cast<char *>(samples), frames * 4) / 4;
}

bool writeAudio(const int16_t *samples, size_t frames) {
    return bus.write(reinterpret_cast<const uint8_t *>(samples), frames * 4) == frames * 4;
}
}
