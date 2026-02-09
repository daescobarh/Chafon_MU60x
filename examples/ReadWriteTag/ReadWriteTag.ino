/**
 * @file ReadWriteTag.ino
 * @brief Example of reading and writing data to RFID tags
 * @version 1.0.0
 * @date 2026-01-07
 *
 * This example demonstrates how to:
 * - Read data from a specific memory bank of a tag
 * - Write data to a tag's USER memory bank
 * - Handle access passwords
 *
 * WARNING: Be careful when writing to tags, especially the EPC and RESERVED banks.
 * Writing incorrect data may damage or lock the tag permanently.
 *
 * Hardware connections: Same as BasicInventory example
 */

#include <ChafonMU60x.h>
#include <MU60xSerialInterface.h>

#define READER_SERIAL Serial1

MU60xSerialInterface serialInterface(READER_SERIAL);
ChafonMU60x reader(&serialInterface);

// Example tag EPC (replace with your actual tag's EPC)
uint8_t targetEPC[] = {0xE2, 0x80, 0x11, 0x95, 0x20, 0x00, 0x01, 0x23, 0x45, 0x67, 0x89, 0xAB};
uint8_t epcLength = 12;

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    ; // Wait for serial port
  }

  Serial.println("Chafon MU60x - Read/Write Tag Example");
  Serial.println("======================================");

  // Initialize reader
  Serial.println("Initializing reader...");
  if (!reader.begin()) {
    Serial.println("Failed to initialize reader!");
    while (1) delay(1000);
  }
  Serial.println("Reader initialized!");

  // Set RF power
  reader.setRFPower(30);
  reader.setBeeper(1);

  delay(1000);
}

void loop() {
  Serial.println("\n=== Menu ===");
  Serial.println("1. Scan for tags");
  Serial.println("2. Read USER memory");
  Serial.println("3. Write to USER memory");
  Serial.println("4. Read TID");
  Serial.println("Enter option (1-4):");

  while (Serial.available() == 0) {
    delay(100);
  }

  char option = Serial.read();
  // Clear remaining characters
  while (Serial.available() > 0) {
    Serial.read();
  }

  switch (option) {
    case '1':
      scanTags();
      break;
    case '2':
      readUserMemory();
      break;
    case '3':
      writeUserMemory();
      break;
    case '4':
      readTID();
      break;
    default:
      Serial.println("Invalid option!");
      break;
  }

  delay(500);
}

void scanTags() {
  Serial.println("\nScanning for tags...");

  TagInfo tags[16];
  uint8_t numTags = 0;

  if (reader.inventory(tags, 16, &numTags)) {
    if (numTags > 0) {
      Serial.print("Found ");
      Serial.print(numTags);
      Serial.println(" tag(s):");

      for (uint8_t i = 0; i < numTags; i++) {
        Serial.print("\nTag #");
        Serial.print(i + 1);
        Serial.print(" EPC: ");
        for (uint8_t j = 0; j < tags[i].epcLen; j++) {
          if (tags[i].epc[j] < 0x10) Serial.print("0");
          Serial.print(tags[i].epc[j], HEX);
          if (j < tags[i].epcLen - 1) Serial.print(" ");
        }
        Serial.print(" (RSSI: ");
        Serial.print(tags[i].rssi);
        Serial.println(" dBm)");

        // Update target EPC with first found tag
        if (i == 0) {
          memcpy(targetEPC, tags[i].epc, tags[i].epcLen);
          epcLength = tags[i].epcLen;
          Serial.println("  -> Set as target for read/write operations");
        }
      }
    } else {
      Serial.println("No tags found!");
    }
  } else {
    Serial.print("Scan failed! Status: 0x");
    Serial.println(reader.getLastStatus(), HEX);
  }
}

void readUserMemory() {
  Serial.println("\nReading USER memory from target tag...");
  Serial.print("Target EPC: ");
  printHex(targetEPC, epcLength);

  // Read 4 words (8 bytes) from USER memory starting at address 0
  uint8_t readData[16];
  uint8_t wordCount = 4;
  uint16_t startAddress = 0;

  if (reader.readTag(targetEPC, epcLength, MU60X_BANK_USER,
                     startAddress, wordCount, readData, nullptr)) {
    Serial.println("Read successful!");
    Serial.print("Data: ");
    printHex(readData, wordCount * 2);

    // Try to print as ASCII if printable
    Serial.print("ASCII: ");
    for (uint8_t i = 0; i < wordCount * 2; i++) {
      if (readData[i] >= 32 && readData[i] <= 126) {
        Serial.print((char)readData[i]);
      } else {
        Serial.print('.');
      }
    }
    Serial.println();
  } else {
    Serial.print("Read failed! Status: 0x");
    Serial.println(reader.getLastStatus(), HEX);
  }
}

void writeUserMemory() {
  Serial.println("\nWriting to USER memory of target tag...");
  Serial.print("Target EPC: ");
  printHex(targetEPC, epcLength);

  // Data to write: "CHAFON!" (7 bytes, padded to 8 bytes / 4 words)
  uint8_t writeData[] = {
    'C', 'H', 'A', 'F',
    'O', 'N', '!', 0x00
  };
  uint8_t wordCount = 4; // 4 words = 8 bytes
  uint16_t startAddress = 0;

  Serial.print("Writing data: ");
  printHex(writeData, wordCount * 2);

  if (reader.writeTag(targetEPC, epcLength, MU60X_BANK_USER,
                      startAddress, wordCount, writeData, nullptr)) {
    Serial.println("Write successful!");

    // Verify by reading back
    Serial.println("Verifying...");
    delay(100);
    readUserMemory();
  } else {
    Serial.print("Write failed! Status: 0x");
    Serial.println(reader.getLastStatus(), HEX);
  }
}

void readTID() {
  Serial.println("\nReading TID from target tag...");
  Serial.print("Target EPC: ");
  printHex(targetEPC, epcLength);

  // Read 6 words (12 bytes) from TID memory
  uint8_t readData[16];
  uint8_t wordCount = 6;
  uint16_t startAddress = 0;

  if (reader.readTag(targetEPC, epcLength, MU60X_BANK_TID,
                     startAddress, wordCount, readData, nullptr)) {
    Serial.println("TID read successful!");
    Serial.print("TID: ");
    printHex(readData, wordCount * 2);
  } else {
    Serial.print("TID read failed! Status: 0x");
    Serial.println(reader.getLastStatus(), HEX);
  }
}

void printHex(const uint8_t* data, size_t length) {
  for (size_t i = 0; i < length; i++) {
    if (data[i] < 0x10) Serial.print("0");
    Serial.print(data[i], HEX);
    if (i < length - 1) Serial.print(" ");
  }
  Serial.println();
}
