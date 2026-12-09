# USB Camera

[简体中文](README_ZH.md)

## What It Does

Decode an external USB camera’s MJPEG stream to RGB565 and display a live preview.

## Hardware Required

Board, USB data cable and a USB UVC camera supporting MJPEG at a compatible resolution.

## How to Run

Follow the [Arduino setup](../../README.md), open [16_usb_camera.ino](16_usb_camera.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

Before a camera connects and after it disconnects, the black screen shows `Camera not detected` in the center. During streaming, the 640 × 480 image is centered with black side margins. The monitor reports the selected stream format and measured preview FPS.

## Troubleshooting

Connect a UVC camera advertising 640 × 480 MJPEG through the J3 Host adapter and view logs on the separate UART port. If enumeration reports `Configuration descriptor larger than control transfer max length`, the camera exceeds the official 4.0.0 board package's 256-byte configuration descriptor limit.
