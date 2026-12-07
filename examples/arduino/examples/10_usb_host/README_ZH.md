# USB Host

[English](README.md)

## 功能

通过 Host 接口枚举外接 USB 设备。

## 硬件需求

开发板、USB 数据线及接入开发板 Host 接口的 USB 设备。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [10_usb_host.ino](10_usb_host.ino) 并上传。串口监视器设为 115200 波特率。

## 预期现象

接入时输出速度、配置、VID、PID 和类别，拔出时输出断开事件。

## 常见问题

使用 UART 接口查看日志，确保 5 V 电源可以驱动外接设备。
