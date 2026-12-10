// ESP32-S31-Touch-LCD-4.3C: automatic board checks and touchscreen dashboard.
#include <S31Board.h>
#include <S31Usb.h>
#include "BoardChecks.h"
#include "Dashboard.h"

constexpr bool usbHostOnly = false;
constexpr bool scanWifi = true;
constexpr bool playSpeakerTone = true;

void setup() {
    Serial.begin(115200);
    if (usbHostOnly) {
        s31::require(beginUsbMonitor() == ESP_OK, "USB Host");
        Serial.println("USB Host ready. Connect a device to J3.");
        return;
    }
    s31::require(beginDashboard(), "dashboard display");
    s31::require(startBoardChecks(scanWifi, playSpeakerTone), "board checks");
}

void loop() {
    if (!usbHostOnly) {
        serviceDashboard();
    }
    delay(5);
}
