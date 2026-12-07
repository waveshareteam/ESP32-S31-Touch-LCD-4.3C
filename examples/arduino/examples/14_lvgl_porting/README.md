# LVGL Porting

[简体中文](README_ZH.md)

## What It Does

Run the LVGL media UI with RGB display and GT911 touch input.

## Hardware Required

Board with its LCD/touch assembly attached and a USB data cable.

## How to Run

Follow the [Arduino setup](../../README.md), open [14_lvgl_porting.ino](14_lvgl_porting.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

The panel shows an animated image, generated video and live frame-rate readings. Tap the controls to interact.

## Troubleshooting

Use the included LVGL library together with its adjacent lv_conf.h.
