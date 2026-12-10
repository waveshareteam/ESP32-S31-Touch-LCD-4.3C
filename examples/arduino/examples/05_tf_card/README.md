# TF Card

[简体中文](README_ZH.md)

## What It Does

Mount the TF card using four-bit SDMMC and verify a file by reading it back.

## Hardware Required

Board, USB data cable and a FAT-formatted TF card.

## How to Run

Follow the [Arduino setup](../../README.md), open [05_tf_card.ino](05_tf_card.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

The monitor reports a successful readback and lists root entries.

## Troubleshooting

The sketch overwrites `/s31-test.txt`. Use a writable FAT card.
