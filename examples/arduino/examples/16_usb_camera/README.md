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

On Arduino-ESP32 4.0.0, check for `USB host configuration descriptor limit: 3072 bytes` on the UART monitor after reset. If it is missing, update the board library and upload again. With the camera on J3, `USB device descriptor` reports its VID/PID, `UVC camera connected` confirms UVC detection, and `LCD preview FPS` reports displayed frames.
