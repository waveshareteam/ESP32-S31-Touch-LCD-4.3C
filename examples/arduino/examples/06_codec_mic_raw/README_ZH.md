# Codec Microphone Raw Capture

[English](README.md)

## 功能

通过 ES8389 以 48 kHz 采集有符号 16 位立体声 PCM。

## 硬件需求

带双板载麦克风的开发板及 USB 数据线。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [06_codec_mic_raw.ino](06_codec_mic_raw.ino) 并上传。串口监视器设为 115200 波特率。

## 预期现象

分别靠近两个麦克风说话，在串口监视器中观察左右声道采样值。采集期间扬声器功放保持关闭。

## 常见问题

连接 UART 数据口并将串口监视器设为 115200 波特率。
