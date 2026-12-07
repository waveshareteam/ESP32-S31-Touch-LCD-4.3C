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

After the ready message, test hotplug with a USB flash drive connected directly to J3 and check the peripheral's 5 V supply. If the log reports `Configuration descriptor larger than control transfer max length`, the device exceeds the official 4.0.0 board package's 256-byte configuration descriptor limit.
