# USB Host

[简体中文](README_ZH.md)

## What It Does

Enumerate USB devices on the Host connector.

## Hardware Required

Connect the computer to the Type-C UART port with a USB data cable. Connect the peripheral to the four-pin J3 connector using the board's USB Host adapter cable.

## How to Run

Follow the [Arduino setup](../../README.md), set **USB CDC On Boot** to **Disabled**, and upload [10_usb_host.ino](10_usb_host.ino). Open the serial monitor at 115200 baud and reset the board to see `USB Host ready`.

## Expected Result

Plugging in a device prints its speed, configuration, VID, PID and class. Unplugging prints a disconnect event.

## Troubleshooting

The board library prints `USB host configuration descriptor limit: 3072 bytes` at startup on Arduino-ESP32 4.0.0. If a previous build reports a descriptor size error, update the board library and upload the sketch again.
