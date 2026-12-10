# RGB LCD

[简体中文](README_ZH.md)

## What It Does

Cycle through eight LCD test patterns using two RGB565 frame buffers in PSRAM.

## Hardware Required

Board with its LCD attached and a USB data cable.

## How to Run

Follow the [Arduino setup](../../README.md), open [11_rgb_lcd.ino](11_rgb_lcd.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

The 800 × 480 LCD switches once per second from white to red, green, blue, eight color bars, a checkerboard, a gradient and a black cross with a black border. The sequence repeats.

## Troubleshooting

Select ESP32S31 Dev Module so the S31 OPI PSRAM configuration is used.
