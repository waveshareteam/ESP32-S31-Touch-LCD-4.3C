# PCF85063ATL RTC

[简体中文](README_ZH.md)

## What It Does

Read the PCF85063ATL calendar and count its 1 Hz interrupt.

## Hardware Required

Board and USB data cable.

## How to Run

Follow the [Arduino setup](../../README.md), open [02_rtc_pcf85063atl.ino](02_rtc_pcf85063atl.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

The time and interrupt count advance once per second.

## Troubleshooting

After oscillator power loss, the sketch initializes the clock to 2026-01-01 12:00:00.
