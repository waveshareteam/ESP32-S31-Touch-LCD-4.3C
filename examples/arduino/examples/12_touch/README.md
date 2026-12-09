# Touch

[简体中文](README_ZH.md)

## What It Does

Draw trails for up to five simultaneous GT911 touch points.

## Hardware Required

Board with its LCD/touch assembly attached and a USB data cable.

## How to Run

Follow the [Arduino setup](../../README.md), open [12_touch.ino](12_touch.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

Touching the light gray page leaves 11 × 11 pixel marks. A five-finger touch draws red, green, blue, orange and magenta marks. The serial monitor reports each point’s coordinates and strength.

## Troubleshooting

The origin is at the upper left. Tap the cyan block at the upper right to clear the page.
