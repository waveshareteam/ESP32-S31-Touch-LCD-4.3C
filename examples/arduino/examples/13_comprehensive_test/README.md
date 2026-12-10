# Comprehensive Test

[简体中文](README_ZH.md)

## What It Does

Run the same 12 automatic and manual test cards as the ESP-IDF dashboard. The header tracks totals and progress, and the footer shows stereo microphone levels, touch count and the latest event.

## Hardware Required

Board and USB data cable; add a battery, FAT-formatted TF card, speaker, USB device and compatible RS485/CAN-FD converter for the corresponding tests.

## How to Run

Follow the [Arduino setup](../../README.md), upload [13_comprehensive_test.ino](13_comprehensive_test.ino) and monitor the UART port at 115200 baud. Options at the top of the sketch disable the Wi-Fi scan or speaker tone, or select USB Host only mode.

For the converter test, connect the board's A/B to the converter's A/B, CANH/CANL to CANH/CANL, and the reference grounds. Terminate each end of the CAN bus with 120 Ω. Select **transparent conversion in both directions**, disable serial frame information and ID fields, and set RS485 to **115200, 8N1**. Select **CAN FD, standard ID 0x123, 500 kbit/s arbitration, 2 Mbit/s data, BRS off** and allow reception of ID 0x123. Save the settings, exit configuration mode and reset the board.

## Expected Result

Tap or drag across the test area to leave a touch trail; the first press sets TOUCH to PASS. Plug a USB device into J3 to see its VID/PID, listen for the two-second startup test tone, and speak into each microphone to check its meter. The serial monitor prints the test summary.

The CANFD card checks the 64 bytes sent over CAN and returned over RS485. The RS485 card checks a different 64-byte payload sent over RS485 and returned over CAN with ID 0x123. Each direction has a two-second receive window and shows PASS and `64/64B` when all bytes match in order.

## Troubleshooting

The MIC numbers use the same PCM activity units as example 06. If the card shows `PCM at full scale`, check the range and clipping count for each channel on UART. Each complete block contains 256 samples per channel.

If the CANFD card reports a byte mismatch, check whether the converter adds a header or ID to its serial output. If the RS485 card shows `0/64B`, check the converter's transmit frame type and CAN ID. LCD, MIC and SPEAKER show MANUAL so you can confirm the picture, microphone response and test tone.
