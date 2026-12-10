# QMI8658 IMU

[简体中文](README_ZH.md)

## What It Does

Read QMI8658 acceleration, angular velocity and temperature.

## Hardware Required

Board and USB data cable.

## How to Run

Follow the [Arduino setup](../../README.md), open [03_imu_qmi8658.ino](03_imu_qmi8658.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

Move the board to change the readings in g and degrees per second.

## Troubleshooting

The driver probes both device addresses, 0x6B and 0x6A.
