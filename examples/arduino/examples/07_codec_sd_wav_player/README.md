# Codec SD WAV Player

[简体中文](README_ZH.md)

## What It Does

Play mono or stereo 16-bit PCM WAV audio from the TF card.

## Hardware Required

Board, USB data cable, FAT-formatted TF card and a speaker connected to the speaker output.

## How to Run

Follow the [Arduino setup](../../README.md), open [07_codec_sd_wav_player.ino](07_codec_sd_wav_player.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

The track repeats through the speaker. Mono samples play on both channels.

## Troubleshooting

Copy [test.wav](../../../esp-idf/07_codec_sd_wav_player/test.wav) to the card root. The sketch also accepts the first root WAV file if test.wav is absent.
