// Connect an external USB device to the Host port. Read descriptors over the UART port at 115200 baud.
#include <S31Board.h>
#include <S31Usb.h>

void setup() {
    Serial.begin(115200);
    s31::require(beginUsbMonitor() == ESP_OK, "USB Host");
    Serial.println("Waiting for a USB device");
}

void loop() {
    delay(100);  // The host and client tasks handle plug and unplug events.
}
