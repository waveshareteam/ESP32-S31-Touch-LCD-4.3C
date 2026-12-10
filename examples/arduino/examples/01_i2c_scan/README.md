# I2C Scan

[简体中文](README_ZH.md)

## What It Does

Scan the shared I2C bus after waking the GT911.

## Hardware Required

Board and USB data cable; no external I2C device is required.

## How to Run

Follow the [Arduino setup](../../README.md), open [01_i2c_scan.ino](01_i2c_scan.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

The monitor lists responding 7-bit addresses every three seconds.

## Troubleshooting

Connect a battery for the gauge to respond at 0x55.
