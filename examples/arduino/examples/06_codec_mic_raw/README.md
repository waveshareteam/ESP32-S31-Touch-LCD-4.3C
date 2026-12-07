# Codec Microphone Raw Capture

[简体中文](README_ZH.md)

## What It Does

Capture signed 16-bit stereo PCM from the ES8389 at 48 kHz.

## Hardware Required

Board with its two onboard microphones and a USB data cable.

## How to Run

Follow the [Arduino setup](../../README.md), open [06_codec_mic_raw.ino](06_codec_mic_raw.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

Speak near each microphone and compare the left and right samples in the serial monitor. The speaker amplifier stays off during capture.

## Troubleshooting

Use the UART data port and set the monitor to 115200 baud.
