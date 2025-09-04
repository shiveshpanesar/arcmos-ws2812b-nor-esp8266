#include <Adafruit_SPIFlash.h>
#include <LittleFS.h>

#define FLASH_CS D8 // Chip Select for W25Q128

// Transport layer for the external SPI flash
Adafruit_FlashTransport_SPI flashTransport(FLASH_CS, SPI);
Adafruit_SPIFlash flash(&flashTransport);

void setup()
{
    Serial.begin(115200);
    while (!Serial)
        delay(10);

    Serial.println("\nW25Q128 test with ESP8266");

    if (!flash.begin())
    {
        Serial.println("Error: could not initialize W25Q128!");
        while (1)
            ;
    }

    Serial.println("Flash initialized.");

    // LittleFS on top of external flash
    if (!LittleFS.begin())
    {
        Serial.println("No LittleFS found, formatting...");
        LittleFS.format();
        LittleFS.begin();
    }

    // Write a file
    File f = LittleFS.open("/hello.txt", "w");
    if (f)
    {
        f.println("Hello from W25Q128 external flash!");
        f.close();
        Serial.println("File written.");
    }
    else
    {
        Serial.println("File open failed!");
    }

    // List files
    Dir dir = LittleFS.openDir("/");
    while (dir.next())
    {
        Serial.print("File: ");
        Serial.print(dir.fileName());
        Serial.print(" (");
        Serial.print(dir.fileSize());
        Serial.println(" bytes)");
    }

    // Read back the file
    File r = LittleFS.open("/hello.txt", "r");
    if (r)
    {
        Serial.println("Reading /hello.txt:");
        while (r.available())
        {
            Serial.write(r.read());
        }
        r.close();
    }
}

void loop() {}
