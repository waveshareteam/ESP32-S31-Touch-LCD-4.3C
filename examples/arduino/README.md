# Arduino Examples

[简体中文](README_ZH.md)

## Build and upload

1. In Arduino IDE Boards Manager install the esp32 package version in the [product configuration](../../.github/product.json).
2. Set the sketchbook location to `examples/arduino`, or copy the library folders and `lv_conf.h` together into your sketchbook’s `libraries` directory.
3. Select **ESP32S31 Dev Module**, **Flash Size → 16MB**, and **Partition Scheme → 16M Flash (3MB APP/9.9MB FATFS)**. This board definition uses OPI PSRAM by default.
4. Connect the board’s UART USB port, open the sketch with the matching directory name and upload. Open the monitor at 115200 baud. Use the separate Host connector for USB peripherals.

## Examples

| Example | Function |
| --- | --- |
| [01_i2c_scan](examples/01_i2c_scan/README.md) | Scan the shared I2C bus after waking the GT911. |
| [02_rtc_pcf85063atl](examples/02_rtc_pcf85063atl/README.md) | Read the PCF85063ATL calendar and count its 1 Hz interrupt. |
| [03_imu_qmi8658](examples/03_imu_qmi8658/README.md) | Read QMI8658 acceleration, angular velocity and temperature. |
| [04_bat_bq27220](examples/04_bat_bq27220/README.md) | Read the BQ27220 battery gauge. |
| [05_tf_card](examples/05_tf_card/README.md) | Mount the TF card using four-bit SDMMC and verify a file by reading it back. |
| [06_codec_mic_raw](examples/06_codec_mic_raw/README.md) | Capture signed 16-bit stereo PCM from the ES8389 at 48 kHz. |
| [07_codec_sd_wav_player](examples/07_codec_sd_wav_player/README.md) | Play mono or stereo 16-bit PCM WAV audio from the TF card. |
| [08_rs485](examples/08_rs485/README.md) | Exchange half-duplex RS485 data with a peer. |
| [09_canfd](examples/09_canfd/README.md) | Send 16-byte CAN-FD frames and print incoming FD frames. |
| [10_usb_host](examples/10_usb_host/README.md) | Enumerate USB devices on the Host connector. |
| [11_rgb_lcd](examples/11_rgb_lcd/README.md) | Cycle through eight LCD test patterns using two RGB565 frame buffers in PSRAM. |
| [12_touch](examples/12_touch/README.md) | Draw trails for up to five simultaneous GT911 touch points. |
| [13_comprehensive_test](examples/13_comprehensive_test/README.md) | Run a touchscreen dashboard for the onboard peripherals and the external RS485/CAN-FD bridge. |
| [14_lvgl_porting](examples/14_lvgl_porting/README.md) | Run the LVGL media UI with RGB display and GT911 touch input. |
| [16_usb_camera](examples/16_usb_camera/README.md) | Decode an external USB camera’s MJPEG stream to RGB565 and display a live preview. |
