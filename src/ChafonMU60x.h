/**
 * @file ChafonMU60x.h
 * @brief Main library for Chafon MU60x series UHF RFID reader modules
 * @version 1.0.0
 * @date 2026-01-07
 *
 * This library provides a high-level interface for controlling MU60x series
 * UHF RFID readers (MU601, MU602, MU606, MU608) using various communication
 * interfaces (UART, I2C, SPI).
 */

#ifndef CHAFON_MU60X_H
#define CHAFON_MU60X_H

#include <Arduino.h>
#include "MU60xInterface.h"

// Protocol constants
#define MU60X_HEADER            0xA0
#define MU60X_DEFAULT_ADDRESS   0x00
#define MU60X_MAX_DATA_LENGTH   256
#define MU60X_DEFAULT_TIMEOUT   1000  // ms
#define MU60X_MAX_EPC_LENGTH    64    // bytes
#define MU60X_DEFAULT_SAMPLE_TIME  100   // ms

// Command codes
#define MU60X_CMD_INVENTORY             0x80
#define MU60X_CMD_READ_TAG              0x81
#define MU60X_CMD_WRITE_TAG             0x82
#define MU60X_CMD_LOCK_TAG              0x83
#define MU60X_CMD_KILL_TAG              0x84
#define MU60X_CMD_SET_ACCESS_PWD        0x85
#define MU60X_CMD_SET_KILL_PWD          0x86
#define MU60X_CMD_REAL_TIME_INVENTORY   0x89
#define MU60X_CMD_STOP_INVENTORY        0x8C
#define MU60X_CMD_GET_INVENTORY_BUFFER  0x90
#define MU60X_CMD_RESET_INVENTORY       0x94
#define MU60X_CMD_RESET                 0x70
#define MU60X_CMD_GET_FIRMWARE          0x72
#define MU60X_CMD_SET_UART              0x73
#define MU60X_CMD_GET_READER_INFO       0x74
#define MU60X_CMD_SET_ADDRESS           0x75
#define MU60X_CMD_SET_RF_POWER          0x76
#define MU60X_CMD_GET_RF_POWER          0x77
#define MU60X_CMD_SET_FREQUENCY         0x78
#define MU60X_CMD_GET_FREQUENCY         0x79
#define MU60X_CMD_SET_BEEPER            0x7A
#define MU60X_CMD_GET_BEEPER            0x7B
#define MU60X_CMD_SET_GPIO              0x7C
#define MU60X_CMD_GET_GPIO              0x7D
#define MU60X_CMD_SET_ANT_CHECK         0x7E
#define MU60X_CMD_GET_ANT_CHECK         0x7F

// Status Error Codes
#define MU60X_STATUS_SUCCESS                0x10
#define MU60X_STATUS_CHECKSUM_ERROR         0x11
#define MU60X_STATUS_NO_RESPONSE            0x12
#define MU60X_STATUS_NO_PAYLOAD             0x13
#define MU60X_STATUS_INCOMPLETE_RESPONSE    0x14
#define MU60X_STATUS_INVALID_CMD            0x15
#define MU60X_STATUS_INVALID_ADDR           0x16
#define MU60X_STATUS_SEND_COMMAND_FAIL      0x17
#define MU60X_STATUS_PTR_NULL               0x18

// Error code table
#define MU60X_COMMAND_SUCCESS                           0x10 // The command was successfully completed
#define MU60X_COMMAND_FAIL                              0x11 // The command execution failed
#define MU60X_CUSTOM_INVENTORY_COMPLETE                 0x12 // Customized inventory is complete
#define MU60X_FAST_SW_ANT_INV_COMPLETE                  0x13 // Multiple antenna polling is complete
#define MU60X_MCU_RESET_ERROR                           0x20 // CPU reset error
#define MU60X_CW_ON_ERROR                               0x21 // Open CW error
#define MU60X_ANTENNA_MISSING_ERROR                     0x22 // The antenna is not connected
#define MU60X_WRITE_FLASH_ERROR                         0x23 // Flash write error
#define MU60X_READ_FLASH_ERROR                          0x24 // Flash read error
#define MU60X_SET_OUT_PWR_ERROR                         0x25 // The transmit power is set incorrectly
#define MU60X_TAG_INVENTORY_ERROR                       0x31 // Inventory tag error
#define MU60X_TAG_READ_ERROR                            0x32 // Read the tag incorrectly
#define MU60X_TAG_WRITE_ERROR                           0x33 // Tagging error
#define MU60X_TAG_LOCK_ERROR                            0x34 // the lock tag is incorrect
#define MU60X_TAG_KILL_ERROR                            0x35 // The inactivated tag is incorrect
#define MU60X_NO_TAG_ERROR                              0x36 // The tag is not operable
#define MU60X_INV_OK_BUT_ACC_FAIL                       0x37 // Successful inventory but access failed
#define MU60X_ACCESS_PWD_ERROR                          0x40 // The access tag is incorrect or the access password is incorrect
#define MU60X_PARAMETER_INVALID                         0x41 // Invalid parameter
#define MU60X_PARM_INV_WORDCOUNT_TOO_LONG               0x42 // WordCnt the parameter exceeds the specified length
#define MU60X_PARM_INV_MEMBANK_OVERFLOW                 0x43 // MemBank parameter exceeds the range
#define MU60X_PARM_INV_LOCK_REG_OVERFLOW                0x44 // The Lock data area parameter is out of range
#define MU60X_PARM_INV_LOCK__ACTION_OUTRANGE            0x45 // Lock Action parameter is out of range
#define MU60X_PARM_READER_ADDRESS_INVALID               0x46 // The reade address is invalid
#define MU60X_PARM_INV_ANT_ID_OUTRANGE                  0x47 // Antenna_id exceeds the range
#define MU60X_PARM_INV_OUTPUT_PWR_OUTRANGE              0x48 // Output power parameter is out of range
#define MU60X_PARM_INV_FREQ_REG_OUTRANGE                0x49 // The RF specification area parameter is out of range
#define MU60X_PARM_INV_BAUDRATE_OUTRANGE                0x4A // Baud rate parameter is out of range
#define MU60X_PARM_EPC_MATCH_LEN_TOO_LONG               0x4C // The EPC matching length exceeds the limit
#define MU60X_PARM_EPC_MATCH_LEN_ERROR                  0x4D // EPC matching length is incorrect
#define MU60X_PARM_INV_EPC_MATCH_MODE                   0x4E // EPC matching parameters are out of range
#define MU60X_PARM_INV_FREQ_RANGE                       0x4F // The frequency range setting parameter is incorrect
#define MU60X_FAIL_TO_GET_RN16                          0x50 // The RN16 cannot receive the tag
#define MU60X_RF_CHIP_FAIL_TO_RESPONSE                  0x53 //The RF chip is not responsive
#define MU60X_FAIL_TO_ACHV_DESIRED_OUTPUT_PWR           0x54 // The output does not reach the specified output power
#define MU60X_COPYRIGHT_AUTH_FAIL                       0x55 // The copyright certification was not passed
#define MU60X_SPECTRUM_REGULATION_ERROR                 0x56 // The spectrum specification setting is incorrect
#define MU60X_OUTPUT_PWR_TOO_LOW                        0x57 // The output power is too low
#define MU60X_GB_SM7_DOUBLE_IDENTIFY_FAILED             0x58 // The national standard bidirectional autentication failed
#define MU60X_GB_SM7_DOUBLE_IDENTIFY_SUCCESS            0x59 // The national standard bidirectional autentication succeeded
#define MU60X_GB_TAG_BE_SHORT_OF_POWER                  0x60 // The tag power is insufficient
#define MU60X_GB_TAG_PERMISSION_ERROR                   0x61 // Insufficient autority
#define MU60X_GB_TAG_MEMORY_OVER_LIMIT                  0x62 // Memory area exceeded
#define MU60X_GB_TAG_MEMORY_LOCKED                      0x63 // Memory is locked
#define MU60X_GB_TAG_PWS_ERROR                          0x64 // Password error
#define MU60X_GB_IDENTIFY_ERROR                         0x65 // Authentication failed
#define MU60X_GB_UNNOWN_ERROR                           0x66 // Unknown error
#define MU60X_DEFAULT_ERROR                             0xFF // Default error code


// Memory bank definitions
#define MU60X_BANK_RESERVED             0x00
#define MU60X_BANK_EPC                  0x01
#define MU60X_BANK_TID                  0x02
#define MU60X_BANK_USER                 0x03

enum MU60xModel {
    MU60X_MODEL_UNKNOWN = 0,
    MU60X_MODEL_MU601 = 1,
    MU60X_MODEL_MU602 = 2,
    MU60X_MODEL_MU606 = 6,
    MU60X_MODEL_MU608 = 8
};

/**
 * @struct TagInfo
 * @brief Structure to hold RFID tag information
 */
struct TagInfo {
    uint8_t epc[MU60X_MAX_EPC_LENGTH]; // EPC data
    uint8_t epcLen;                    // EPC length in bytes
    int32_t rssi;                      // Signal strength
    uint16_t pc;                       // Protocol control
    uint8_t antenna;                   // Antenna number
    uint32_t freq;                     // Frequency used
    uint32_t count;                    // Read count

    TagInfo() : epcLen(0), rssi(0), pc(0), antenna(0), freq(0), count(0) {
        memset(epc, 0, sizeof(epc));
    }
};

/**
 * @struct FirmwareInfo
 * @brief Structure to hold firmware version information
 */
struct FirmwareInfo {
    uint8_t major;
    uint8_t minor;
    uint8_t model;

    FirmwareInfo() : major(0), minor(0), model(0) {}
};

/**
 * @class ChafonMU60x
 * @brief Main class for controlling MU60x series UHF RFID readers
 */
class ChafonMU60x {
public:
    /**
     * @brief Constructor
     * @param interface Pointer to the communication interface implementation
     * @param debugInterface Pointer to the debug interface (optional, nullptr for production)
     * @param address Reader address (default: 0x00)
     */
    ChafonMU60x(MU60xInterface* interface, MU60xInterface* debugInterface = nullptr, uint8_t address = MU60X_DEFAULT_ADDRESS);

    /**
     * @brief Initialize the reader
     * @return true if initialization was successful, false otherwise
     */
    bool begin();

    /**
     * @brief Close communication with the reader
     */
    void end();

    /**
     * @brief Set the reader address
     * @param address New address (0x00-0xFF)
     */
    void setAddress(uint8_t address);

    /**
     * @brief Set the communication timeout
     * @param timeout Timeout in milliseconds
     */
    void setTimeout(unsigned long timeout);

    // Information commands
    /**
     * @brief Get firmware version
     * @param info Pointer to FirmwareInfo structure to store the result
     * @return true if successful, false otherwise
     */
    bool getFirmwareVersion(FirmwareInfo* info);

    /**
     * @brief Get reader hardware information
     * @param hwVersion Pointer to store hardware version (4 bytes)
     * @param model Pointer to store model number (2 bytes)
     * @return true if successful, false otherwise
     */
    bool getReaderInfo(uint8_t* hwVersion, uint16_t* model);

    // RF configuration
    /**
     * @brief Set RF output power
     * @param power Power level in dBm (0-33 dBm)
     * @return true if successful, false otherwise
     */
    bool setRFPower(uint8_t power);

    /**
     * @brief Get RF output power
     * @param power Pointer to store current power level in dBm
     * @return true if successful, false otherwise
     */
    bool getRFPower(uint8_t* power);

    /**
     * @brief Set operating frequency range
     * @param startFreq Start frequency in KHz
     * @param endFreq End frequency in KHz
     * @return true if successful, false otherwise
     */
    bool setFrequency(uint32_t startFreq, uint32_t endFreq);

    /**
     * @brief Get operating frequency range
     * @param startFreq Pointer to store start frequency in KHz
     * @param endFreq Pointer to store end frequency in KHz
     * @return true if successful, false otherwise
     */
    bool getFrequency(uint32_t* startFreq, uint32_t* endFreq);

    // Tag operations
    /**
     * @brief Perform inventory to detect tags
     * @param tags Array to store detected tags
     * @param maxTags Maximum number of tags to detect
     * @param numTags Pointer to store the actual number of tags detected
     * @return true if successful, false otherwise
     */
    bool inventory(TagInfo* tags, uint8_t maxTags, uint8_t* numTags);

    /**
     * @brief Perform real-time inventory to detect tags
     * @return true if successful, false otherwise
     */
    bool startRealTimeInventory();

    /**
     * @brief Stop real-time inventory
     * @return true if successful, false otherwise
    */
    bool stopRealTimeInventory();

    /**
     * @brief Get tags detected during real-time inventory
     * @param tags Array to store detected tags
     * @param maxTags Maximum number of tags to detect
     * @param numTags Pointer to store the actual number of tags detected
     * @return true if successful, false otherwise
     */
    bool realTimeInventoryHandler(TagInfo* tags, uint8_t maxTags, uint8_t* numTags);

    /**
     * @brief Reset reader module
     * @return true if successful, false otherwise
     */
    bool reset();

    /**
     * @brief Read data from a tag
     * @param epc EPC of the tag to read
     * @param epcLen Length of the EPC in bytes
     * @param bank Memory bank to read from
     * @param address Starting address in the bank
     * @param wordCount Number of 16-bit words to read
     * @param data Buffer to store the read data
     * @param accessPwd Access password (4 bytes)
     * @return true if successful, false otherwise
     */
    bool readTag(const uint8_t* epc, uint8_t epcLen, uint8_t bank,
                 uint32_t address, uint16_t wordCount, uint8_t* data,
                 const uint8_t* accessPwd = nullptr);


    bool read6C(uint8_t memBank, uint32_t wordAdd, uint16_t wordCnt,
                        uint32_t password, uint8_t* outData,
                        uint16_t* outLen, uint8_t* outErrCode,
                        uint8_t* outAntId);

    bool readPCandEPC(uint8_t* epc, uint16_t* epcWords);

    bool selectByEPC(const uint8_t* epc, uint16_t epcBytes);
    bool clearSelect(); 

    bool readPCandEPCWithRetries(uint8_t* epc, uint16_t* epcWords,
                             uint8_t retries, uint16_t delayMs);


    /**
     * @brief Write data to a tag
     * @param epc EPC of the tag to write
     * @param epcLen Length of the EPC in bytes
     * @param bank Memory bank to write to
     * @param address Starting address in the bank
     * @param wordCount Number of 16-bit words to write
     * @param data Data to write
     * @param accessPwd Access password (4 bytes)
     * @return true if successful, false otherwise
     */
    bool writeTag(const uint8_t* epc, uint8_t epcLen, uint8_t bank,
                  uint32_t address, uint16_t wordCount, const uint8_t* data,
                  const uint8_t* accessPwd = nullptr);
    
    bool write6C(uint32_t password, uint8_t memBank, uint32_t wordAdd,
             uint16_t wordCnt, const uint8_t* wordData,
             uint8_t* outErrCode);


    bool writeEPCStable(const uint8_t* newEpc, uint16_t epcBytes,
                    uint8_t maxRetries, uint16_t retryDelayMs,
                    uint8_t* outErrCode);



    /**
     * @brief Set beeper mode
     * @param mode Beeper mode (0=off, 1=on)
     * @return true if successful, false otherwise
     */
    bool setBeeper(uint8_t mode);

    /**
     * @brief Get beeper mode
     * @param mode Pointer to store current beeper mode
     * @return true if successful, false otherwise
     */
    bool getBeeper(uint8_t* mode);

    /**
     * @brief Get the last status code from the reader
     * @return Status code
     */
    uint8_t getLastStatus() const { return _lastStatus; }

    /**
     * @brief Get the last error code from the reader
     * @return Error code
     */
    uint8_t getLastErrorCode() const { return _errorCode; }

    /**
     * @brief Get the last status code as a human-readable string for debugging
     * @return String describing the last status code
     */
    const char* getLastStatusString() const;

    /**
     * @brief Get the last error code as a human-readable string for debugging
     * @return String describing the last error code
     */
    const char* getLastErrorCodeString() const;

    /**
     * @brief Get real-time inventory status
     * @return true if real-time inventory is active, false otherwise        
     */
    bool isRealTimeInventoryActive() const {return _realTimeInventoryActive; };

    /**
     * @brief Set sample time for real-time inventory
     * @param sampleTime Sample time in milliseconds    
     */
    void setSampleTime(uint32_t sampleTime) { _sampleTime = sampleTime; };

    /**
     * @brief Extract ID from EPC (last 31 bits)
     * @param tag TagInfo structure containing the EPC
     * @param epcLen Length of the EPC in bytes
     * @return Extracted ID as a 32-bit unsigned integer
     */
    uint32_t getIdFromEPC (TagInfo tag, size_t epcLen);

    void enableDebug(bool enable) { _debugEnabled = enable; }


private:
    MU60xInterface* _interface;
    MU60xInterface* _debugInterface;
    uint8_t _address;
    unsigned long _timeout;
    uint8_t _lastStatus;
    uint8_t _errorCode = MU60X_DEFAULT_ERROR;
    bool _realTimeInventoryActive = false;
    uint32_t _sampleTime = MU60X_DEFAULT_SAMPLE_TIME;
    bool _debugEnabled = false;

    // Internal buffer for packet construction
    uint8_t _txBuffer[MU60X_MAX_DATA_LENGTH + 10];
    uint8_t _rxBuffer[MU60X_MAX_DATA_LENGTH + 10];


    /**
     * @brief Calculate LRC checksum
     * @param buffer Data buffer
     * @param length Length of data
     * @return Checksum byte
     */
    uint8_t calculateChecksum(const uint8_t* buffer, size_t length);

    /**
     * @brief Build a packet for transmission
     * @param cmd Command code
     * @param data Data payload
     * @param dataLen Length of data payload
     * @param packet Buffer to store the built packet
     * @return Total packet length
     */
    size_t buildPacket(uint8_t cmd, const uint8_t* data, size_t dataLen, uint8_t* packet);

    /**
     * @brief Send a command packet
     * @param cmd Command code
     * @param data Data payload
     * @param dataLen Length of data payload
     * @return true if sent successfully, false otherwise
     */
    bool sendCommand(uint8_t cmd, const uint8_t* data = nullptr, size_t dataLen = 0);

    /**
     * @brief Receive and parse response packet
     * @param expectedCmd Expected command code in response
     * @param data Buffer to store received data
     * @param maxDataLen Maximum data length
     * @param receivedDataLen Pointer to store actual received data length
     * @return true if received successfully, false otherwise
     */
    bool receiveResponse(uint8_t expectedCmd, uint8_t* data, size_t maxDataLen, size_t* receivedDataLen);

    /**
     * @brief Send command and wait for response
     * @param cmd Command code
     * @param sendData Data to send
     * @param sendLen Length of data to send
     * @param recvData Buffer to store received data
     * @param maxRecvLen Maximum receive data length
     * @param recvLen Pointer to store actual received data length
     * @return true if successful, false otherwise
     */
    bool sendAndReceive(uint8_t cmd, const uint8_t* sendData, size_t sendLen,
                       uint8_t* recvData, size_t maxRecvLen, size_t* recvLen);


    void printHexBuffer(const uint8_t* buf, size_t len);

    void emptyBuffer();
};

#endif // CHAFON_MU60X_H
