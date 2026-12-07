# USB Camera

[English](README.md)

## 功能

将外接 USB 摄像头的 MJPEG 视频解码为 RGB565 并显示实时预览。

## 硬件需求

开发板、USB 数据线及支持兼容分辨率 MJPEG 输出的 USB UVC 摄像头。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [16_usb_camera.ino](16_usb_camera.ino) 并上传。串口监视器设为 115200 波特率。

## 预期现象

640 × 480 图像在 LCD 上居中显示，串口输出协商格式和实测预览帧率。

## 常见问题

使用支持 640 × 480 MJPEG 的 UVC 摄像头，通过独立 UART 接口查看日志。
