# Codec SD WAV Player

[English](README.md)

## 功能

从 TF 卡播放单声道或立体声 16 位 PCM WAV 音频。

## 硬件需求

开发板、USB 数据线、FAT 格式 TF 卡及接入扬声器接口的扬声器。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [07_codec_sd_wav_player.ino](07_codec_sd_wav_player.ino) 并上传。串口监视器设为 115200 波特率。

## 预期现象

扬声器循环播放音轨，单声道采样会复制到两个声道。

## 常见问题

将 [test.wav](../../../esp-idf/07_codec_sd_wav_player/test.wav) 放入卡根目录。缺少此文件时播放根目录中找到的第一个 WAV 文件。
