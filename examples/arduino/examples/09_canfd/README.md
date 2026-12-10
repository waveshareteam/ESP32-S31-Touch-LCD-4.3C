# CAN-FD

[简体中文](README_ZH.md)

## What It Does

Send 16-byte CAN-FD frames and print incoming FD frames.

## Hardware Required

Board, USB data cable and an active CAN-FD peer on a correctly terminated bus.

## How to Run

Follow the [Arduino setup](../../README.md), open [09_canfd.ino](09_canfd.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

The peer receives ID 0x123 and the monitor prints received identifiers and data.

## Troubleshooting

Use a terminated bus and an active FD peer at 500 kbit/s arbitration and 2 Mbit/s data.
