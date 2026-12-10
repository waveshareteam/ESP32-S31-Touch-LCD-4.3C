// Insert a FAT TF card. Verify a test file and list the root directory at 115200 baud.
#include <SD_MMC.h>
#include <S31Board.h>

const char testPath[] = "/s31-test.txt";
const char message[] = "Four-bit SDMMC readback";

void setup() {
    Serial.begin(115200);
    s31::require(s31::beginCard(), "TF card");
    File output = SD_MMC.open(testPath, FILE_WRITE);
    s31::require(output && output.print(message) == strlen(message), "write test file");
    output.close();
    File input = SD_MMC.open(testPath);
    s31::require(input && input.readString() == message, "verify test file");
    Serial.println("Readback passed");
}

void loop() {
    File root = SD_MMC.open("/");
    for (File entry = root.openNextFile(); entry; entry = root.openNextFile()) {
        Serial.printf("%s  %lu bytes\n", entry.name(), (unsigned long)entry.size());
    }
    delay(3000);
}
