# Comprehensive Test

[English](README.md)

## 功能

在与 ESP-IDF 综合测试相同的 12 张卡片上查看自动和手动测试结果。顶部汇总状态和进度，底部显示双麦电平、触摸计数和最近事件。

## 硬件需求

开发板及 USB 数据线；相应测试还需电池、FAT 格式 TF 卡、扬声器、USB 设备及兼容的 RS485/CAN-FD 转换器。

## 怎么运行

按 [Arduino 使用说明](../../README_ZH.md) 设置开发板和库，打开 [13_comprehensive_test.ino](13_comprehensive_test.ino) 并上传，使用 UART 口以 115200 波特率查看日志。草图开头可关闭 Wi-Fi 扫描、关闭测试音或选择仅 USB Host 模式。

测试外接转换器时，将开发板 A/B 接转换器 A/B，CANH/CANL 接 CANH/CANL，连接参考地，CAN 总线两端各接 120 Ω 终端电阻。转换器选择**透明转换、双向**，关闭附加帧信息和帧 ID，RS485 设为 **115200、8N1**。CAN 设为 **CAN FD、标准帧、发送 ID 0x123、仲裁 500 kbit/s、数据 2 Mbit/s、BRS（CANFD 加速）关闭**，允许接收 0x123。保存设置并退出配置模式，再复位开发板。

## 预期现象

点击或拖动测试区域可显示触点轨迹，首次点击后 TOUCH 显示 PASS；将设备接入 J3，USB HOST 显示 VID/PID。听取开机自检的 2 秒测试音，然后对着左右麦克风说话，观察电平条；串口会输出各项测试汇总。

CANFD 卡片核对从 CAN 发出、经转换器回到 RS485 的 64 字节；RS485 卡片核对从 RS485 发出、经转换器以 ID 0x123 回到 CAN 的另一组 64 字节。两个方向各有 2 秒接收时间，数据完整且顺序一致时，对应卡片显示 PASS 和 `64/64B`。

## 常见问题

MIC 数字和示例 06 的 `activity` 使用相同的 PCM 电平单位。如果卡片显示 `PCM at full scale`，通过 UART 查看两个声道的取值范围和触顶数；每批完整数据含每声道 256 个样本。

若 CANFD 卡片报字节不匹配，检查转换器串口输出中是否附加了帧头或 ID。若 RS485 卡片显示 `0/64B`，检查转换器发送的 CAN 帧类型和 ID。LCD、MIC 和 SPEAKER 显示 MANUAL 时，请分别观察画面、电平和试听测试音。
