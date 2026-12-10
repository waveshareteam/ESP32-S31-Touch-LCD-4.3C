# LVGL Porting

[English](README.md)

## 功能

通过 RGB 屏和 GT911 触摸运行 LVGL 媒体界面。

## 硬件需求

已连接 LCD 及触摸组件的开发板及 USB 数据线。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [14_lvgl_porting.ino](14_lvgl_porting.ino) 并上传。串口监视器设为 115200 波特率。

## 预期现象

视频下方的 `video`、`LCD` 和 `ui` 分别显示每秒生成的视频帧数、LCD 每秒完成的画面更新次数和 UI 定时器频率。点击标题下六个按钮中的任意一个，可在 33 ms（Turbo ON）与 66 ms（ECO）的目标视频更新间隔之间切换。

## 常见问题

请同时使用随附的 LVGL 库和与库目录同级的 lv_conf.h。
