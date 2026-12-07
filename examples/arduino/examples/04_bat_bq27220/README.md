# BQ27220 Battery Gauge

[简体中文](README_ZH.md)

## What It Does

Read the BQ27220 battery gauge.

## Hardware Required

Board, USB data cable and a compatible battery connected to the battery socket.

## How to Run

Follow the [Arduino setup](../../README.md), open [04_bat_bq27220.ino](04_bat_bq27220.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

The monitor shows voltage, signed current, temperature, capacity, charge and health.

## Troubleshooting

The gauge is battery-powered. Failed reads are retried every two seconds.
