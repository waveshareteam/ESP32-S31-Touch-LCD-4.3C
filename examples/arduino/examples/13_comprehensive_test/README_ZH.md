# Comprehensive Test

[English](README.md)

## 功能

在与 ESP-IDF 综合测试相同的 12 张卡片上查看自动和手动测试结果。顶部汇总状态和进度，底部显示双麦电平、触摸计数和最近事件。

## 硬件需求

开发板及 USB 数据线；相应测试还需电池、FAT 格式 TF 卡、扬声器、USB 设备及兼容的 RS485/CAN-FD 转换器。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [13_comprehensive_test.ino](13_comprehensive_test.ino) 并上传，使用 UART 口以 115200 波特率查看日志。草图开头可关闭 Wi-Fi 扫描、关闭测试音或选择仅 USB Host 模式。

## 预期现象

点击或拖动测试区域可显示触点轨迹，首次点击后 TOUCH 显示 PASS；将设备接入 J3，USB HOST 显示 VID/PID。听取开机自检的 2 秒测试音，然后对着左右麦克风说话，观察电平条；串口会输出各项测试汇总。

## 常见问题

MIC 数字和示例 06 的 `activity` 使用相同的 PCM 电平单位。如果卡片显示 `PCM at full scale`，通过 UART 查看两个声道的取值范围和触顶数；每批完整数据含每声道 256 个样本。

RS485 和 CANFD 需要外接双向转换器，启用帧信息和标识符字段，用 69 字节串口帧承载 64 字节 CAN-FD 数据。LCD、MIC 和 SPEAKER 显示 MANUAL 时，请分别观察画面、电平和试听测试音。
