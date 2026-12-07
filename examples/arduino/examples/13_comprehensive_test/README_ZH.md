# Comprehensive Test

[English](README.md)

## 功能

通过触摸仪表盘测试板载外设及外接 RS485/CAN-FD 桥接器。

## 硬件需求

开发板及 USB 数据线；相应测试还需电池、FAT 格式 TF 卡、扬声器、USB 设备及兼容的 RS485/CAN-FD 转换器。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [13_comprehensive_test.ino](13_comprehensive_test.ino) 并上传。串口监视器设为 115200 波特率。

## 预期现象

仪表盘显示 RTC、运动传感器、电池、TF、Wi-Fi、USB 及桥接结果。观察双麦电平，点击按钮重放测试音。

## 常见问题

转换器需启用帧信息和标识符字段，用 69 字节串口帧承载 64 字节 CAN-FD 数据。
