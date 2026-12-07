# RGB LCD

[简体中文](README_ZH.md)

## What It Does

Display color bars using two RGB565 frame buffers in PSRAM.

## Hardware Required

Board with its LCD attached and a USB data cable.

## How to Run

Follow the [Arduino setup](../../README.md), open [11_rgb_lcd.ino](11_rgb_lcd.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

Full-screen color bars shift once per second on the 800 × 480 display.

## Troubleshooting

Select ESP32S31 Dev Module so the S31 OPI PSRAM configuration is used.
