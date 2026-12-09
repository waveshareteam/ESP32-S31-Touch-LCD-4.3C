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

static bool checkCodecRegister(uint8_t reg, uint8_t mask, uint8_t expected) {
    int value = 0;
    if (codec->get_reg(codec, reg, &value)) {
        Serial.printf("ES8389 register 0x%02x read failed\n", reg);
        return false;
    }
    if ((value & mask) != expected) {
        Serial.printf("ES8389 reg 0x%02x=0x%02x, expected 0x%02x with mask 0x%02x\n",
                      reg, value, expected, mask);
        return false;
    }
    return true;
}

static bool startAudio(uint32_t sampleRate, esp_codec_dec_work_mode_t mode) {
    const bool playback = (mode & ESP_CODEC_DEV_WORK_MODE_DAC) != 0;
    const bool capture = (mode & ESP_CODEC_DEV_WORK_MODE_ADC) != 0;
    pinMode(ampEnable, OUTPUT);
    digitalWrite(ampEnable, LOW);
    bus.setPins(audioBclk, audioWs, playback ? audioOut : -1, capture ? audioIn : -1);
    if (!bus.begin(I2S_MODE_STD, sampleRate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
        return false;
    }
    if (!capture) {
        // The ES8389 DAC reference configuration uses 64 BCLKs for each stereo frame.
        // Keep the DMA samples at 16 bits and let I2S pad each slot to 32 bits.
        i2s_std_slot_config_t slots =
            I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
        slots.slot_bit_width = I2S_SLOT_BIT_WIDTH_32BIT;
        slots.ws_width = 32;
        if (i2s_channel_disable(bus.txChan()) != ESP_OK ||
            i2s_channel_reconfig_std_slot(bus.txChan(), &slots) != ESP_OK ||
            i2s_channel_enable(bus.txChan()) != ESP_OK) {
            return false;
        }
    }
    control.is_open = controlReady;
    control.read_reg = readCodec;
    control.write_reg = writeCodec;
    es8389_codec_cfg_t cfg = {};
    cfg.ctrl_if = &control;
    cfg.pa_pin = -1;
    cfg.no_dac_ref = capture;
    cfg.codec_mode = mode;
    codec = es8389_codec_new(&cfg);
    esp_codec_dev_sample_info_t format = {};
    format.sample_rate = sampleRate;
    format.channel = 2;
    format.bits_per_sample = 16;
    if (!codec || codec->set_fs(codec, &format) || codec->enable(codec, true)) {
        return false;
    }
    if (capture) {
        // 1.536 MHz BCLK is the codec reference for two 16-bit slots at 48 kHz.
        const uint8_t clocks[][2] = {{5, 0x45}, {6, 0xa4}, {7, 0xd0}, {9, 0xd1}};
        // Leave 12 dB more headroom for speech close to the onboard microphones.
        const float gainDb = playback ? 18.0f : 6.5f;
        if (sampleRate != 48000 || codec->set_mic_gain(codec, gainDb) ||
            !checkCodecRegister(0x02, 0xc0, 0x40) ||  // Clock source is BCLK.
            !checkCodecRegister(0x23, 0x80, 0x00)) {   // Both slots carry ADC data.
            return false;
        }
        for (const auto &setting : clocks) {
            if (codec->set_reg(codec, setting[0], setting[1]) ||
                !checkCodecRegister(setting[0], 0xff, setting[1])) {
                return false;
            }
        }
    }
    if (playback) {
        if (codec->set_vol(codec, -18.0f)) {
            return false;
        }
        digitalWrite(ampEnable, HIGH);
    }
    return true;
}

bool beginMicrophones() {
    return startAudio(48000, ESP_CODEC_DEV_WORK_MODE_ADC);
}

bool beginAudio(uint32_t sampleRate, bool capture) {
    return startAudio(sampleRate, capture ? ESP_CODEC_DEV_WORK_MODE_BOTH : ESP_CODEC_DEV_WORK_MODE_DAC);
}

void endAudio() {
    digitalWrite(ampEnable, LOW);
    if (codec) {
        codec->close(codec);
        // es8389_codec_new allocates the interface and its private state in one block.
        free(const_cast<audio_codec_if_t *>(codec));
        codec = nullptr;
    }
    bus.end();
}

size_t readAudio(int16_t *samples, size_t frames) {
    return bus.readBytes(reinterpret_cast<char *>(samples), frames * 4) / 4;
}

bool writeAudio(const int16_t *samples, size_t frames) {
    return bus.write(reinterpret_cast<const uint8_t *>(samples), frames * 4) == frames * 4;
}
}
