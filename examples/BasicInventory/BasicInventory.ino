/**
 * @file BasicInventory.ino
 * @brief Basic example of using the ChafonMU60x library for tag inventory
 * @version 1.0.0
 * @date 2026-01-07
 *
 * This example demonstrates how to:
 * - Initialize the MU60x reader with Serial communication
 * - Get firmware version
 * - Configure RF power
 * - Perform inventory to detect RFID tags
 * - Display tag information
 *
 * Hardware connections:
 * - MU60x TX -> Arduino RX (e.g., pin 10 for SoftwareSerial)
 * - MU60x RX -> Arduino TX (e.g., pin 11 for SoftwareSerial)
 * - MU60x GND -> Arduino GND
 * - MU60x VCC -> Arduino 5V (or appropriate voltage)
 *
 * For HardwareSerial (ESP32, Mega, etc.):
 * - Use Serial1, Serial2, etc. instead of SoftwareSerial
 */

#include <ChafonMU60x.h>
#include <MU60xSerialInterface.h>

// For Arduino boards with limited hardware serial ports
// Uncomment if using SoftwareSerial
// #include <SoftwareSerial.h>
// SoftwareSerial mySerial(10, 11); // RX, TX

// For boards with multiple hardware serial ports (ESP32, Mega, etc.)
// Use Serial1, Serial2, etc.
#define READER_SERIAL Serial1

// Create serial interface with default baud rate (115200)
MU60xSerialInterface serialInterface(READER_SERIAL);

// Create reader instance with default address (0x00)
ChafonMU60x reader(&serialInterface);

void setup() {
  // Initialize debug serial
  Serial.begin(115200);
  Serial1.begin(115200);
  while (!Serial) {
    ; // Wait for serial port to connect (needed for native USB)
  }

  Serial.println("Chafon MU60x RFID Reader - Basic Inventory Example");
  Serial.println("===================================================");

  // Initialize the reader
  Serial.println("Initializing reader...");
  if (!reader.begin()) {
    Serial.println("Failed to initialize reader!");
    while (1) {
      delay(1000);
    }
  }
  Serial.println("Reader initialized successfully!");

  // Get firmware version
  FirmwareInfo fwInfo;
  if (reader.getFirmwareVersion(&fwInfo)) {
    Serial.print("Firmware version: ");
    Serial.print(fwInfo.major);
    Serial.print(".");
    Serial.print(fwInfo.minor);
    Serial.print(".");
    Serial.println(fwInfo.patch);
  } else {
    Serial.println("Failed to get firmware version");
  }

  // Set RF power to 30 dBm
  Serial.println("Setting RF power to 30 dBm...");
  if (reader.setRFPower(30)) {
    Serial.println("RF power set successfully");
  } else {
    Serial.println("Failed to set RF power");
  }

  // Verify RF power setting
  uint8_t power;
  if (reader.getRFPower(&power)) {
    Serial.print("Current RF power: ");
    Serial.print(power);
    Serial.println(" dBm");
  }

  // Enable beeper
  Serial.println("Enabling beeper...");
  reader.setBeeper(1);

  Serial.println("\nReady to scan tags!");
  Serial.println("Place RFID tags near the reader antenna...\n");
}

void loop() {
  // Perform inventory
  TagInfo tags[16]; // Buffer for up to 16 tags
  uint8_t numTags = 0;

  if (reader.inventory(tags, 16, &numTags)) {
    if (numTags > 0) {
      Serial.print("Found ");
      Serial.print(numTags);
      Serial.println(" tag(s):");
      Serial.println("----------------------------------------");

      for (uint8_t i = 0; i < numTags; i++) {
        Serial.print("Tag #");
        Serial.print(i + 1);
        Serial.println(":");

        // Print EPC
        Serial.print("  EPC: ");
        for (uint8_t j = 0; j < tags[i].epcLen; j++) {
          if (tags[i].epc[j] < 0x10) Serial.print("0");
          Serial.print(tags[i].epc[j], HEX);
          Serial.print(" ");
        }
        Serial.println();

        // Print PC (Protocol Control)
        Serial.print("  PC: 0x");
        Serial.println(tags[i].pc, HEX);

        // Print RSSI
        Serial.print("  RSSI: ");
        Serial.print(tags[i].rssi);
        Serial.println(" dBm");

        // Print Antenna
        Serial.print("  Antenna: ");
        Serial.println(tags[i].antenna);

        Serial.println();
      }

      Serial.println("----------------------------------------\n");
    }
  } else {
    // Check if error or just no tags
    uint8_t status = reader.getLastStatus();
    if (status != MU60X_STATUS_NO_TAG && status != MU60X_STATUS_SUCCESS) {
      Serial.print("Inventory error! Status: 0x");
      Serial.println(status, HEX);
    }
  }

  // Wait before next scan
  delay(1000);
}
