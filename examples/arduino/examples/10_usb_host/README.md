# USB Host

[简体中文](README_ZH.md)

## What It Does

Enumerate USB devices on the Host connector.

## Hardware Required

Board, USB data cable and a USB device connected to the board’s host interface.

## How to Run

Follow the [Arduino setup](../../README.md), open [10_usb_host.ino](10_usb_host.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

Plugging in a device prints its speed, configuration, VID, PID and class. Unplugging prints a disconnect event.

## Troubleshooting

Use the UART connector for logs and supply enough 5 V power for the USB device.
