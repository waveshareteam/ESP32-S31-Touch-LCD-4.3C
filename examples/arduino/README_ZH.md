# Arduino 示例

[English](README.md)

## 开发与上传

1. 在 Arduino IDE 的开发板管理器中安装[产品配置](../../.github/product.json)指定版本的 esp32 板包。
2. 将本仓库的 `examples/arduino` 设为项目文件夹，或把 `libraries` 下的库目录及 `lv_conf.h` 一起复制到现有项目文件夹的 `libraries` 中。
3. 选择 **ESP32S31 Dev Module**，将 **Flash Size** 设为 **16MB**，**Partition Scheme** 设为 **16M Flash (3MB APP/9.9MB FATFS)**。该板型默认使用 OPI PSRAM。
4. 连接板上的 UART USB 接口，打开所需的同名草图并上传，串口监视器设为 115200。外接 USB 设备使用 Host 接口。

## 示例

| 示例 | 功能 |
| --- | --- |
| [01_i2c_scan](examples/01_i2c_scan/README_ZH.md) | 唤醒 GT911 后扫描共享 I²C 总线。 |
| [02_rtc_pcf85063atl](examples/02_rtc_pcf85063atl/README_ZH.md) | 读取 PCF85063ATL 日历时间并统计 1 Hz 中断。 |
| [03_imu_qmi8658](examples/03_imu_qmi8658/README_ZH.md) | 读取 QMI8658 加速度、角速度和温度。 |
| [04_bat_bq27220](examples/04_bat_bq27220/README_ZH.md) | 读取 BQ27220 电池电量计。 |
| [05_tf_card](examples/05_tf_card/README_ZH.md) | 使用四线 SDMMC 挂载 TF 卡，写入并读回文件。 |
| [06_codec_mic_raw](examples/06_codec_mic_raw/README_ZH.md) | 通过 ES8389 以 48 kHz 采集有符号 16 位立体声 PCM。 |
| [07_codec_sd_wav_player](examples/07_codec_sd_wav_player/README_ZH.md) | 从 TF 卡播放单声道或立体声 16 位 PCM WAV 音频。 |
| [08_rs485](examples/08_rs485/README_ZH.md) | 与对端设备进行半双工 RS485 收发。 |
| [09_canfd](examples/09_canfd/README_ZH.md) | 发送 16 字节 CAN-FD 帧，并输出收到的 FD 帧。 |
| [10_usb_host](examples/10_usb_host/README_ZH.md) | 通过 Host 接口枚举外接 USB 设备。 |
| [11_rgb_lcd](examples/11_rgb_lcd/README_ZH.md) | 用 PSRAM 中的两个 RGB565 帧缓冲轮播八幅 LCD 测试图案。 |
| [12_touch](examples/12_touch/README_ZH.md) | 读取 GT911 的最多五个同时触点，并用不同颜色绘制轨迹。 |
| [13_comprehensive_test](examples/13_comprehensive_test/README_ZH.md) | 通过触摸仪表盘测试板载外设及外接 RS485/CAN-FD 桥接器。 |
| [14_lvgl_porting](examples/14_lvgl_porting/README_ZH.md) | 通过 RGB 屏和 GT911 触摸运行 LVGL 媒体界面。 |
| [16_usb_camera](examples/16_usb_camera/README_ZH.md) | 将外接 USB 摄像头的 MJPEG 视频解码为 RGB565 并显示实时预览。 |
