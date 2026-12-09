# Comprehensive Test

[简体中文](README_ZH.md)

## What It Does

Run the same 12 automatic and manual test cards as the ESP-IDF dashboard. The header tracks totals and progress, and the footer shows stereo microphone levels, touch count and the latest event.

## Hardware Required

Board and USB data cable; add a battery, FAT-formatted TF card, speaker, USB device and compatible RS485/CAN-FD converter for the corresponding tests.

## How to Run

Follow the [Arduino setup](../../README.md), upload [13_comprehensive_test.ino](13_comprehensive_test.ino) and monitor the UART port at 115200 baud. Options at the top of the sketch disable the Wi-Fi scan or speaker tone, or select USB Host only mode.

## Expected Result

Tap or drag across the test area to leave a touch trail; the first press sets TOUCH to PASS. Plug a USB device into J3 to see its VID/PID, listen for the two-second startup test tone, and speak into each microphone to check its meter. The serial monitor prints the test summary.

## Troubleshooting

The MIC numbers use the same PCM activity units as example 06. If the card shows `PCM at full scale`, check the range and clipping count for each channel on UART. Each complete block contains 256 samples per channel.

The RS485 and CANFD tests require a bidirectional converter with frame-info and ID fields enabled for 69-byte serial frames carrying 64-byte CAN-FD payloads. LCD, MIC and SPEAKER show MANUAL so you can confirm the picture, microphone response and test tone.
