# Codec Microphone Raw Capture

[简体中文](README_ZH.md)

## What It Does

Capture signed 16-bit stereo PCM from the ES8389 at 48 kHz.

## Hardware Required

Board with its two onboard microphones and a USB data cable.

## How to Run

Follow the [Arduino setup](../../README.md), open [06_codec_mic_raw.ino](06_codec_mic_raw.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

Observe a quiet room, then speak near each microphone. Each printed block shows its first stereo PCM sample, the signed range of each channel, the mean absolute deviation from its mean (`activity`) and the number of samples at either digital limit (`clipped`). Capture uses 6.5 dB input gain with the speaker amplifier off.

## Troubleshooting

If a channel repeatedly shows `range=[32767,32767]` or `[-32768,-32768]` and all 256 samples clipped in a quiet room, the raw input is stuck at full scale. Compare the left and right ranges and clipping counts while speaking.
