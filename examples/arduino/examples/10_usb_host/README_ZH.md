# USB Host

[English](README.md)

## 功能

通过 Host 接口枚举外接 USB 设备。

## 硬件需求

用 USB 数据线将电脑连接到开发板的 Type-C UART 口，用配套 USB Host 转接线将外设接到四针 J3 接口。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，将 **USB CDC On Boot** 设为 **Disabled**，打开 [10_usb_host.ino](10_usb_host.ino) 并上传。以 115200 波特率打开串口监视器，复位后应显示 `USB Host ready`。

## 预期现象

接入时输出速度、配置、VID、PID 和类别，拔出时输出断开事件。

## 常见问题

在 Arduino-ESP32 4.0.0 上，板级库启动时会打印 `USB host configuration descriptor limit: 3072 bytes`。若旧固件报配置描述符过长，请更新板级库并重新上传示例。
