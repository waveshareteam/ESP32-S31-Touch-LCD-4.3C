# USB Camera

[简体中文](README_ZH.md)

## What It Does

Decode an external USB camera’s MJPEG stream to RGB565 and display a live preview.

## Hardware Required

Board, USB data cable and a USB UVC camera supporting MJPEG at a compatible resolution.

## How to Run

Follow the [Arduino setup](../../README.md), open [16_usb_camera.ino](16_usb_camera.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

The 640 × 480 image is centered on the LCD. The monitor reports the selected stream format and measured preview FPS.

## Troubleshooting

Use a UVC camera advertising 640 × 480 MJPEG. Connect the monitor through the separate UART port.
