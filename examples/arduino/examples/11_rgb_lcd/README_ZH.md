# RGB LCD

[English](README.md)

## 功能

通过 PSRAM 中的两个 RGB565 帧缓冲显示彩条。

## 硬件需求

已连接 LCD 的开发板及 USB 数据线。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [11_rgb_lcd.ino](11_rgb_lcd.ino) 并上传。串口监视器设为 115200 波特率。

## 预期现象

800 × 480 屏幕上的彩条每秒移动一次。

## 常见问题

选择 ESP32S31 Dev Module，以使用 S31 的 OPI PSRAM 配置。
