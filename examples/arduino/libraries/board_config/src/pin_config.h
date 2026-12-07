#pragma once

namespace s31 {
constexpr int sda = 0, scl = 1;
constexpr int touchInt = 2, touchReset = 46, rtcInt = 3, imuInt = 54;
constexpr int sdEnable = 56, sdClk = 24, sdCmd = 25, sdD0 = 20, sdD1 = 21, sdD2 = 22, sdD3 = 23;
constexpr int audioBclk = 37, audioWs = 38, audioOut = 39, audioIn = 42, ampEnable = 57;
constexpr int rs485Tx = 6, rs485Rx = 7, rs485Rts = 61, canTx = 4, canRx = 5;
constexpr int width = 800, height = 480, backlight = 47;
constexpr int hsync = 44, vsync = 45, de = 43, pclk = 40;
constexpr int rgbPins[] = {8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 33, 34, 35, 36};
}
