#include "S31Board.h"
#include <Wire.h>
#include <SD_MMC.h>

namespace s31 {
static uint8_t imuAddress;
static volatile uint32_t ticks;

void require(bool success, const char *operation) {
    if (!success) {
        Serial.printf("Failed: %s. Check connections and reset.\n", operation);
        while (true) {
            delay(1000);
        }
    }
}

bool beginBus() {
    return Wire.begin(sda, scl, 400000);
}

bool readRegister(uint8_t address, uint8_t reg, void *data, size_t length) {
    Wire.beginTransmission(address);
    Wire.write(reg);
    if (Wire.endTransmission(false) || Wire.requestFrom(address, length) != length) {
        return false;
    }
    return Wire.readBytes(static_cast<uint8_t *>(data), length) == length;
}

bool writeRegister(uint8_t address, uint8_t reg, uint8_t value) {
    Wire.beginTransmission(address);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
}

void wakeTouch() {
    pinMode(touchReset, OUTPUT);
    digitalWrite(touchReset, LOW);
    pinMode(touchInt, OUTPUT);
    digitalWrite(touchInt, LOW);  // Select 7-bit address 0x5D.
    delay(12);
    digitalWrite(touchReset, HIGH);
    delay(55);
    pinMode(touchInt, INPUT);
    delay(50);
}

static uint8_t fromBcd(uint8_t value) {
    return (value >> 4) * 10 + (value & 15);
}

bool readClock(ClockTime &time) {
    uint8_t bytes[7];
    if (!readRegister(0x51, 4, bytes, sizeof(bytes))) {
        return false;
    }
    time = {uint16_t(2000 + fromBcd(bytes[6])), fromBcd(bytes[5] & 31), fromBcd(bytes[3] & 63),
            fromBcd(bytes[2] & 63), fromBcd(bytes[1] & 127), fromBcd(bytes[0] & 127), bool(bytes[0] & 128)};
    return true;
}

static void ARDUINO_ISR_ATTR onClockTick() {
    ++ticks;
}

uint32_t clockTicks() {
    return ticks;
}

bool beginClock() {
    ClockTime time;
    if (!readClock(time)) {
        return false;
    }
    if (time.voltageLow || time.year < 2024 || !time.month || !time.day) {
        const uint8_t initial[] = {0, 0, 0x12, 1, 4, 1, 0x26};
        Wire.beginTransmission(0x51);
        Wire.write(4);
        Wire.write(initial, sizeof(initial));
        if (Wire.endTransmission()) {
            return false;
        }
    }
    pinMode(rtcInt, INPUT_PULLUP);
    attachInterrupt(rtcInt, onClockTick, FALLING);
    uint8_t flags;
    return writeRegister(0x51, 0x11, 0) && readRegister(0x51, 1, &flags, 1) &&
           writeRegister(0x51, 1, flags & ~0x48) && writeRegister(0x51, 0x10, 1) &&
           writeRegister(0x51, 0x11, 0x1e);
}

bool beginMotion(uint8_t &revision) {
    const uint8_t addresses[] = {0x6b, 0x6a};
    for (uint8_t address : addresses) {
        uint8_t id;
        if (readRegister(address, 0, &id, 1) && id == 5) {
            imuAddress = address;
            pinMode(imuInt, INPUT_PULLUP);
            return readRegister(address, 1, &revision, 1) && writeRegister(address, 2, 0x40) &&
                   writeRegister(address, 3, 0x23) && writeRegister(address, 4, 0x53) &&
                   writeRegister(address, 8, 3);
        }
    }
    return false;
}

bool readMotion(Motion &sample) {
    uint8_t status[2];
    int16_t raw[7];
    if (!readRegister(imuAddress, 0x2d, status, 2) || (status[1] & 3) != 3 ||
        !readRegister(imuAddress, 0x33, raw, sizeof(raw))) {
        return false;
    }
    sample.temperatureC = raw[0] / 256.0f;
    for (int i = 0; i < 3; ++i) {
        sample.accelG[i] = raw[1 + i] / 4096.0f;
        sample.gyroDps[i] = raw[4 + i] / 64.0f;
    }
    sample.interruptStatus = status[0];
    sample.status = status[1];
    return true;
}

bool readBattery(Battery &battery) {
    uint16_t temperature;
    if (!readRegister(0x55, 0x06, &temperature, 2) || !readRegister(0x55, 0x08, &battery.millivolts, 2) ||
        !readRegister(0x55, 0x0c, &battery.milliamps, 2) || !readRegister(0x55, 0x10, &battery.remainingMah, 2) ||
        !readRegister(0x55, 0x12, &battery.fullMah, 2) || !readRegister(0x55, 0x2c, &battery.chargePercent, 2) ||
        !readRegister(0x55, 0x2e, &battery.healthPercent, 2)) {
        return false;
    }
    battery.temperatureC = temperature * 0.1f - 273.15f;
    return true;
}

bool beginCard() {
    pinMode(sdEnable, OUTPUT);
    digitalWrite(sdEnable, LOW);
    delay(20);
    return SD_MMC.setPins(sdClk, sdCmd, sdD0, sdD1, sdD2, sdD3) && SD_MMC.begin("/sdcard", false, false);
}

bool beginRs485() {
    Serial1.begin(115200, SERIAL_8N1, rs485Rx, rs485Tx);
    return Serial1.setPins(rs485Rx, rs485Tx, -1, rs485Rts) && Serial1.setMode(UART_MODE_RS485_HALF_DUPLEX);
}
}
