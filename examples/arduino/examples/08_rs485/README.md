# RS485

[简体中文](README_ZH.md)

## What It Does

Exchange half-duplex RS485 data with a peer.

## Hardware Required

Board, USB data cable and an RS485 peer with matching wiring and baud rate.

## How to Run

Follow the [Arduino setup](../../README.md), open [08_rs485.ino](08_rs485.ino) and upload. Set the serial monitor to 115200 baud.

## Expected Result

The peer receives a counter once per second. Incoming bytes appear on the monitor.

## Troubleshooting

Match A/B, common ground and 115200 baud, 8N1 on the peer.
