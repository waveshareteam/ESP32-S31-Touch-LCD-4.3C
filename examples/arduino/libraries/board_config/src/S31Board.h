#pragma once

#include <Arduino.h>
#include "pin_config.h"

namespace s31 {
struct ClockTime {
    uint16_t year;
    uint8_t month, day, hour, minute, second;
    bool voltageLow;
};
struct Motion {
    float temperatureC, accelG[3], gyroDps[3];
    uint8_t interruptStatus, status;
};
struct Battery {
    uint16_t millivolts, remainingMah, fullMah, chargePercent, healthPercent;
    int16_t milliamps;
    float temperatureC;
};
struct CanFrame {
    uint32_t id;
    uint8_t length;
    uint8_t data[64];
};
/** Stop a sketch with an explanatory serial message if initialization fails. */
void require(bool success, const char *operation);
/** Start the shared 400 kHz bus. Returns false on initialization failure. */
bool beginBus();
/** Read length bytes from an 8-bit register, returning false on a bus error. */
bool readRegister(uint8_t address, uint8_t reg, void *data, size_t length);
/** Write a single register. Returns false if the device does not acknowledge. */
bool writeRegister(uint8_t address, uint8_t reg, uint8_t value);
/** Select the GT911 address during reset and wake the touch controller. */
void wakeTouch();
/** Read the RTC calendar and oscillator-stop flag. Returns false on a bus error. */
bool readClock(ClockTime &time);
/** Initialize an invalid calendar and enable the 1 Hz interrupt. Returns false on failure. */
bool beginClock();
/** Return the number of RTC falling edges since beginClock(). */
uint32_t clockTicks();
/** Identify and enable the QMI8658. Write its revision or return false on failure. */
bool beginMotion(uint8_t &revision);
/** Read one fresh sample. Returns false for missing data or a bus error. */
bool readMotion(Motion &sample);
/** Read the battery gauge. Returns false if a required register cannot be read. */
bool readBattery(Battery &battery);
/** Power the TF socket and mount it in four-bit mode. Returns false on failure. */
bool beginCard();
/** Start half-duplex UART1 at 115200 baud. Returns false on configuration failure. */
bool beginRs485();
/** Start the CAN-FD controller at 500 kbit/s arbitration and 2 Mbit/s data. */
bool beginCan();
/** Send a standard-ID FD frame, optionally switching the data bit rate. Returns false on failure or timeout. */
bool sendCan(const CanFrame &frame, bool bitRateSwitch = true);
/** Pop one received CAN-FD frame. Returns false when the queue is empty. */
bool readCan(CanFrame &frame);
/** Configure the RGB panel and two PSRAM frame buffers. Returns false on failure. */
bool beginDisplay(uint8_t brightnessPercent = 100);
/** Set the active-low 5 kHz backlight duty (0 to 100 percent). Returns false on failure. */
bool setDisplayBrightness(uint8_t percent);
/** Return the off-screen RGB565 frame buffer after beginDisplay(). */
uint16_t *backBuffer();
/** Return the current scanout buffer for registering a double-buffered display. */
uint16_t *frontBuffer();
/** Request a full-frame switch and wait for scanout. Returns false on timeout. */
bool present();
/** Read and acknowledge a GT911 report. Returns true for an in-range touch. */
bool readTouch(uint16_t &x, uint16_t &y);
constexpr size_t maxTouchPoints = 5;
struct TouchPoint {
    uint16_t x, y, strength;
};
/** Read one fresh GT911 report, returning the number of in-range contacts, or zero if none. */
size_t readTouchPoints(TouchPoint (&points)[maxTouchPoints]);
/** Start 48 kHz stereo microphone capture with the speaker amplifier off. Returns false on failure. */
bool beginMicrophones();
/** Initialize the ES8389 for stereo playback or duplex capture at the requested rate. */
bool beginAudio(uint32_t sampleRate, bool capture);
/** Mute the amplifier and release the codec and I2S channels before switching audio modes. */
void endAudio();
/** Copy interleaved signed 16-bit stereo frames. Returns the number of frames read. */
size_t readAudio(int16_t *samples, size_t frames);
/** Send interleaved signed 16-bit stereo frames. Returns false on a short write. */
bool writeAudio(const int16_t *samples, size_t frames);
}
