# Codec SD WAV Player

[简体中文](README_ZH.md)

## What It Does

Play mono or stereo 16-bit PCM WAV audio from the TF card.

## Hardware Required

Board, USB data cable, FAT-formatted TF card and a speaker connected to the speaker output.

## How to Run

Follow the [Arduino setup](../../README.md), open [07_codec_sd_wav_player.ino](07_codec_sd_wav_player.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

The track repeats through the speaker. The supplied six-second recording has tones, short silent intervals and a frequency sweep.

## Troubleshooting

Place [test.wav](../../../esp-idf/07_codec_sd_wav_player/test.wav) in the card root and check for `test.wav: 48000 Hz, 2 channel(s)` on the serial monitor. If the sketch selects another WAV, use 16-bit PCM at 8, 16, 44.1, 48 or 96 kHz.
