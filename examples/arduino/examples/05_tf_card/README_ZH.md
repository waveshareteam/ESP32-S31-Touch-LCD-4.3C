# TF Card

[English](README.md)

## 功能

使用四线 SDMMC 挂载 TF 卡，写入并读回文件。

## 硬件需求

开发板、USB 数据线及 FAT 格式的 TF 卡。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [05_tf_card.ino](05_tf_card.ino) 并上传。串口监视器设为 115200 波特率。

## 预期现象

串口输出读回校验结果和根目录列表。

## 常见问题

示例会覆盖 `/s31-test.txt`，请使用可写的 FAT 格式卡。
