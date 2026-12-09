# LVGL Porting

[English](README.md)

## 功能

通过 RGB 屏和 GT911 触摸运行 LVGL 媒体界面。

## 硬件需求

已连接 LCD 及触摸组件的开发板及 USB 数据线。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [14_lvgl_porting.ino](14_lvgl_porting.ino) 并上传。串口监视器设为 115200 波特率。

## 预期现象

媒体页面显示动画、生成的视频和实时帧率。点击标题下六个按钮中的任意一个，可在 33 ms（Turbo ON）与 66 ms（ECO）的目标视频更新间隔之间切换。Arduino 版本的状态栏显示 `PPA: disabled`。

## 常见问题

请同时使用随附的 LVGL 库和与库目录同级的 lv_conf.h。
