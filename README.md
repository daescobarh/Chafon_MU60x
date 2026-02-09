# ChafonMU60x Arduino Library

Arduino library for Chafon MU60x series UHF RFID reader modules (MU601, MU602, MU606, MU608).

## Features

- **Abstracted Communication Interface**: Flexible design allowing for Serial (UART), I2C, and SPI communication
- **Complete Protocol Implementation**: Full support for the MU60x host interface packet protocol
- **Tag Operations**: Inventory, read, write, lock, and kill operations
- **Configuration**: RF power, frequency range, beeper, GPIO, and more
- **Easy to Use**: Simple API with comprehensive examples
- **Well Documented**: Extensive code documentation and usage examples

## Supported Modules

- MU601: Single antenna UHF RFID reader
- MU602: Dual antenna UHF RFID reader
- MU606: Six antenna UHF RFID reader
- MU608: Eight antenna UHF RFID reader

## Installation

### Arduino IDE

1. Download this repository as a ZIP file
2. In Arduino IDE: Sketch -> Include Library -> Add .ZIP Library
3. Select the downloaded ZIP file
4. Restart Arduino IDE

### PlatformIO

Add to your `platformio.ini`:

```ini
lib_deps =
    https://github.com/yourusername/ChafonMU60x.git
```

## Hardware Connection

### UART Connection (Default)

| MU60x Pin | Arduino Pin | Notes |
|-----------|-------------|-------|
| TX        | RX (or pin 10 for SoftwareSerial) | Reader transmit |
| RX        | TX (or pin 11 for SoftwareSerial) | Reader receive |
| GND       | GND | Ground |
| VCC       | 5V or appropriate voltage | Power supply |

**Note**: For boards with multiple hardware serial ports (ESP32, Mega, etc.), use Serial1, Serial2, etc. instead of SoftwareSerial for better performance.

## Quick Start

### Basic Inventory Example

```cpp
#include <ChafonMU60x.h>
#include <MU60xSerialInterface.h>

// Create serial interface
MU60xSerialInterface serialInterface(Serial1);

// Create reader instance
ChafonMU60x reader(&serialInterface);

void setup() {
  Serial.begin(115200);

  // Initialize reader
  if (!reader.begin()) {
    Serial.println("Failed to initialize reader!");
    while(1);
  }

  // Set RF power to 30 dBm
  reader.setRFPower(30);
}

void loop() {
  TagInfo tags[16];
  uint8_t numTags = 0;

  // Scan for tags
  if (reader.inventory(tags, 16, &numTags)) {
    Serial.print("Found ");
    Serial.print(numTags);
    Serial.println(" tags");

    for (uint8_t i = 0; i < numTags; i++) {
      Serial.print("Tag EPC: ");
      for (uint8_t j = 0; j < tags[i].epcLen; j++) {
        Serial.print(tags[i].epc[j], HEX);
        Serial.print(" ");
      }
      Serial.println();
    }
  }

  delay(1000);
}
```

## API Reference

### Main Class: ChafonMU60x

#### Initialization

```cpp
ChafonMU60x(MU60xInterface* interface, uint8_t address = 0x00);
bool begin();
void end();
void setAddress(uint8_t address);
void setTimeout(unsigned long timeout);
```

#### Information Commands

```cpp
bool getFirmwareVersion(FirmwareInfo* info);
bool getReaderInfo(uint8_t* hwVersion, uint16_t* model);
```

#### RF Configuration

```cpp
bool setRFPower(uint8_t power);        // power: 0-33 dBm
bool getRFPower(uint8_t* power);
bool setFrequency(uint32_t startFreq, uint32_t endFreq);  // Frequencies in KHz
bool getFrequency(uint32_t* startFreq, uint32_t* endFreq);
```

#### Tag Operations

```cpp
bool inventory(TagInfo* tags, uint8_t maxTags, uint8_t* numTags);

bool readTag(const uint8_t* epc, uint8_t epcLen, uint8_t bank,
             uint16_t address, uint8_t wordCount, uint8_t* data,
             const uint8_t* accessPwd = nullptr);

bool writeTag(const uint8_t* epc, uint8_t epcLen, uint8_t bank,
              uint16_t address, uint8_t wordCount, const uint8_t* data,
              const uint8_t* accessPwd = nullptr);
```

#### Other Commands

```cpp
bool setBeeper(uint8_t mode);  // 0=off, 1=on
bool getBeeper(uint8_t* mode);
uint8_t getLastStatus();       // Get last error/status code
```

### Memory Banks

- `MU60X_BANK_RESERVED`: Reserved memory (passwords)
- `MU60X_BANK_EPC`: EPC memory
- `MU60X_BANK_TID`: Tag ID (read-only)
- `MU60X_BANK_USER`: User memory

### Status Codes

- `MU60X_STATUS_SUCCESS`: Operation successful
- `MU60X_STATUS_FAIL`: Operation failed
- `MU60X_STATUS_INVALID_CMD`: Invalid command
- `MU60X_STATUS_INVALID_PARAM`: Invalid parameter
- `MU60X_STATUS_NO_TAG`: No tag found
- `MU60X_STATUS_TAG_READ_FAIL`: Tag read failed
- `MU60X_STATUS_TAG_WRITE_FAIL`: Tag write failed
- `MU60X_STATUS_CHECKSUM_ERROR`: Checksum error

## Architecture

The library uses an abstracted interface design:

```
ChafonMU60x (Main class)
    |
    +-- MU60xInterface (Abstract interface)
           |
           +-- MU60xSerialInterface (UART implementation)
           +-- MU60xI2CInterface (I2C - future)
           +-- MU60xSPIInterface (SPI - future)
```

This design allows you to:
- Easily switch between different communication methods
- Extend the library for new communication protocols
- Test the library with mock interfaces

## Examples

The library includes several examples:

1. **BasicInventory**: Simple tag scanning and inventory
2. **ReadWriteTag**: Reading and writing tag memory banks

## Protocol Details

The library implements the Chafon MU60x host interface packet protocol:

**Packet Format**:
```
[Header][Length][Address][Command][Data...][Checksum]
```

- **Header**: Always 0xA0
- **Length**: Address + Command + Data bytes
- **Address**: Reader address (default 0x00)
- **Command**: Command code
- **Data**: Command-specific data
- **Checksum**: LRC checksum

## Contributing

Contributions are welcome! Please feel free to submit pull requests or open issues.

## License

This library is provided as-is for educational and commercial use.

## References

- [Chafon MU60x Series Host Interface Packet Definitions v1.2.1](docs/UHF%20RFID%20Reader_MU60x%20Series_Host%20Interface%20Packet%20Definitions_v1.2.1_EN.pdf)
- ISO/IEC 18000-6C (EPC Gen2) Standard

## Author

Created for use with Chafon MU60x series UHF RFID readers.

## Version History

### v1.0.0 (2026-01-07)
- Initial release
- Serial (UART) interface support
- Basic tag operations (inventory, read, write)
- RF power and frequency configuration
- Complete protocol implementation with checksum verification
