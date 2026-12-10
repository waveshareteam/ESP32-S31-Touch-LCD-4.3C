// Connect an external USB device to the Host port. Read descriptors over the UART port at 115200 baud.
#include <S31Usb.h>

void setup() {
    Serial.begin(115200);
    esp_err_t result = beginUsbMonitor();
    if (result == ESP_OK) {
        Serial.println("USB Host ready. Connect a device to J3.");
    } else {
        Serial.printf("USB Host startup failed: %s\n", esp_err_to_name(result));
    }
}

void loop() {
    delay(100);  // The host and client tasks handle plug and unplug events.
}
