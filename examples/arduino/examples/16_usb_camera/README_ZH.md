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

将支持 640 × 480 MJPEG 的摄像头接到 J3，通过独立 UART 接口从复位开始查看日志。`USB device descriptor: VID=… PID=…` 表示主机已读到设备描述符。如果在此之前反复出现 `Root port reset failed`，故障发生在端口复位阶段。如果已打印 VID/PID，随后出现 `Configuration descriptor larger than control transfer max length`，则配置描述符超过官方 4.0.0 板包的 256 字节上限。
