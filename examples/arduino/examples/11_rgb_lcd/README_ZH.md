# RGB LCD

[English](README.md)

## 功能

用 PSRAM 中的两个 RGB565 帧缓冲轮播八幅 LCD 测试图案。

## 硬件需求

已连接 LCD 的开发板及 USB 数据线。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [11_rgb_lcd.ino](11_rgb_lcd.ino) 并上传。串口监视器设为 115200 波特率。

## 预期现象

800 × 480 屏幕每秒换图，依次显示白、红、绿、蓝纯色，接着是八色条、棋盘格、渐变和白底黑框十字，随后循环。

## 常见问题

选择 ESP32S31 Dev Module，以使用 S31 的 OPI PSRAM 配置。
