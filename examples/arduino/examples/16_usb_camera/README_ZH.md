# USB Camera

[English](README.md)

## 功能

将外接 USB 摄像头的 MJPEG 视频解码为 RGB565 并显示实时预览。

## 硬件需求

开发板、USB 数据线及支持兼容分辨率 MJPEG 输出的 USB UVC 摄像头。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [16_usb_camera.ino](16_usb_camera.ino) 并上传。串口监视器设为 115200 波特率。

## 预期现象

未连接或拔出摄像头时，黑色屏幕中央显示 `Camera not detected`。串流时 640 × 480 图像居中，两侧留黑，串口输出协商格式和实测预览帧率。

## 常见问题

在 Arduino-ESP32 4.0.0 上，复位后通过 UART 查看 `USB host configuration descriptor limit: 3072 bytes`。若缺少这行，请更新板级库并重新上传。摄像头接入 J3 后，`USB device descriptor` 显示 VID/PID，`UVC camera connected` 表示已识别 UVC 设备，`LCD preview FPS` 显示实际预览帧率。
