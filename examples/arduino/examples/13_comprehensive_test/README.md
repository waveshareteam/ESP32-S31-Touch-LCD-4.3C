# Comprehensive Test

[简体中文](README_ZH.md)

## What It Does

Run a touchscreen dashboard for the onboard peripherals and the external RS485/CAN-FD bridge.

## Hardware Required

Board and USB data cable; add a battery, FAT-formatted TF card, speaker, USB device and compatible RS485/CAN-FD converter for the corresponding tests.

## How to Run

Follow the [Arduino setup](../../README.md), open [13_comprehensive_test.ino](13_comprehensive_test.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

The dashboard shows RTC, motion, battery, TF, Wi-Fi, USB and bridge results. Watch both microphone levels and tap to replay the speaker tone.

## Troubleshooting

Enable the converter’s frame-info and ID fields for 69-byte serial frames carrying 64-byte CAN-FD payloads.
