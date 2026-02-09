/**
 * @file ChafonMU60x.cpp
 * @brief Implementation of the ChafonMU60x library
 * @version 1.0.0
 * @date 2026-01-07
 */

#include "ChafonMU60x.h"

ChafonMU60x::ChafonMU60x(MU60xInterface* interface, MU60xInterface* debugInterface, uint8_t address)
    : _interface(interface), _debugInterface(debugInterface), _address(address), _timeout(MU60X_DEFAULT_TIMEOUT), _lastStatus(0) {
    memset(_txBuffer, 0, sizeof(_txBuffer));
    memset(_rxBuffer, 0, sizeof(_rxBuffer));
}

bool ChafonMU60x::begin() {
    if (_interface == nullptr) {
        return false;
    }

    if (!_interface->begin()) {
        return false;
    }


    uint32_t startTime = millis();
    bool success = false;
    while (millis() - startTime < _timeout) {
        success = reset();
        if (success) {
            break;
        }
    }
    if (!success) {
        return false;
    }

    _interface->setTimeout(_timeout);
    _interface->flush();

    return true;
}

void ChafonMU60x::end() {
    if (_interface != nullptr) {
        _interface->end();
    }
}

void ChafonMU60x::setAddress(uint8_t address) {
    _address = address;
}

void ChafonMU60x::setTimeout(unsigned long timeout) {
    _timeout = timeout;
    if (_interface != nullptr) {
        _interface->setTimeout(timeout);
    }
}

uint8_t ChafonMU60x::calculateChecksum(const uint8_t* buffer, size_t length) {
    uint16_t sum = 0;
    for (size_t i = 0; i < length; i++) {
        sum += buffer[i];
    }
    return ((0x100 - (sum % 0x100)) & 0xFF);
}

size_t ChafonMU60x::buildPacket(uint8_t cmd, const uint8_t* data, size_t dataLen, uint8_t* packet) {
    size_t index = 0;

    // Header
    packet[index++] = MU60X_HEADER;

    // Length (Address + Cmd + Data + Checksum)
    packet[index++] = 1 + 1 + dataLen + 1;

    // Address
    packet[index++] = _address;

    // Command
    packet[index++] = cmd;

    // Data
    if (data != nullptr && dataLen > 0) {
        memcpy(&packet[index], data, dataLen);
        index += dataLen;
    }

    // Checksum (from Header to end of Data, excludes checksum byte)
    packet[index] = calculateChecksum(packet, index);
    index++;

    return index;
}

bool ChafonMU60x::sendCommand(uint8_t cmd, const uint8_t* data, size_t dataLen) {
    if (_interface == nullptr) {
        return false;
    }

    // Build packet
    size_t packetLen = buildPacket(cmd, data, dataLen, _txBuffer);

    if (_debugInterface != nullptr && _debugEnabled) {
        _debugInterface->print(F("Sending Packet: "));
        printHexBuffer(_txBuffer, packetLen);
    }

    // Send packet
    size_t written = _interface->write(_txBuffer, packetLen);
   

    return (written == packetLen);
}

bool ChafonMU60x::receiveResponse(uint8_t expectedCmd, uint8_t* data, size_t maxDataLen, size_t* receivedDataLen) {
    if (_interface == nullptr) {
        _lastStatus = MU60X_STATUS_PTR_NULL;
        return false;
    }

    unsigned long startTime = millis();
    size_t index = 0;

    // Wait for header
    while (millis() - startTime < _timeout) {
        if (_interface->available() > 0) {
            int byte = _interface->read();
            if (byte == MU60X_HEADER) {
                _rxBuffer[index++] = byte;
                break;
            }
        }
    }

    if (index == 0) {
        _lastStatus = MU60X_STATUS_NO_RESPONSE;
        return false; // Timeout waiting for header
    }

    // Read length
    startTime = millis();
    while (millis() - startTime < _timeout) {
        if (_interface->available() > 0) {
            _rxBuffer[index++] = _interface->read();
            break;
        }
    }

    if (index < 2) {
        _lastStatus = MU60X_STATUS_NO_PAYLOAD;
        return false; // Timeout waiting for length
    }

    uint8_t length = _rxBuffer[1];
    size_t expectedTotal = 2 + length; // Header + Length + Payload + Checksum

    // Read rest of packet
    startTime = millis();
    while (index < expectedTotal && (millis() - startTime < _timeout)) {
        if (_interface->available() > 0) {
            _rxBuffer[index++] = _interface->read();
        }
    }

    if (index < expectedTotal) {
        _lastStatus = MU60X_STATUS_INCOMPLETE_RESPONSE;
        return false; // Timeout or incomplete packet
    }

    if (_debugInterface != nullptr && _debugEnabled) {
        _debugInterface->print(F("Received Packet: "));
        printHexBuffer(_rxBuffer, index);
    }

    // Verify checksum
    uint8_t calculatedChecksum = calculateChecksum(_rxBuffer, index - 1);
    if (calculatedChecksum != _rxBuffer[index - 1]) {
        _lastStatus = MU60X_STATUS_CHECKSUM_ERROR;
        return false;
    }

    // Verify address
    if (_rxBuffer[2] != _address) {
        _lastStatus = MU60X_STATUS_INVALID_ADDR;
        return false;
    }

    // Verify command
    if (_rxBuffer[3] != expectedCmd) {
        _lastStatus = MU60X_STATUS_INVALID_CMD;
        return false;
    }   

    // Extract data payload
    size_t dataLength = length - 3; // Subtract Address, Cmd and checksum
    if (dataLength > 0 && data != nullptr && maxDataLen > 0) {
        size_t copyLen = (dataLength > maxDataLen) ? maxDataLen : dataLength;
        memcpy(data, &_rxBuffer[4], copyLen);
        if (receivedDataLen != nullptr) {
            *receivedDataLen = copyLen;
        }
    } else if (receivedDataLen != nullptr) {
        *receivedDataLen = 0;
    }

    _lastStatus = MU60X_STATUS_SUCCESS;

    return true;
}

bool ChafonMU60x::sendAndReceive(uint8_t cmd, const uint8_t* sendData, size_t sendLen,
                                  uint8_t* recvData, size_t maxRecvLen, size_t* recvLen) {

    emptyBuffer();
    if (!sendCommand(cmd, sendData, sendLen)) {
        _lastStatus = MU60X_STATUS_SEND_COMMAND_FAIL;
        return false;
    }

    return receiveResponse(cmd, recvData, maxRecvLen, recvLen);
}

bool ChafonMU60x::getFirmwareVersion(FirmwareInfo* info) {
    if (info == nullptr) {
        return false;
    }

    uint8_t recvData[16];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_GET_FIRMWARE, nullptr, 0, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    if (_lastStatus != MU60X_STATUS_SUCCESS) {
        return false;
    }

    // Parse firmware version (Status + Version data)
    if (recvLen >= 3) {
        info->major = recvData[0];
        info->minor = recvData[1];
        info->model = recvData[2];
        return true;
    }


    return false;
}

bool ChafonMU60x::getReaderInfo(uint8_t* hwVersion, uint16_t* model) {
    uint8_t recvData[16];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_GET_READER_INFO, nullptr, 0, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    if (_lastStatus != MU60X_STATUS_SUCCESS) {
        return false;
    }

    // Parse reader info (Status + HW version (4) + Model (2))
    if (recvLen >= 7 && hwVersion != nullptr && model != nullptr) {
        memcpy(hwVersion, &recvData[1], 4);
        *model = (recvData[5] << 8) | recvData[6];
        return true;
    }

    return false;
}

bool ChafonMU60x::setRFPower(uint8_t power) {
    if (power > 33) {
        return false;
    }

    uint8_t actPower;
    getRFPower(&actPower);

    if (actPower == power) {
        return true;
    }

    uint8_t sendData[1] = { power };
    uint8_t recvData[8];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_SET_RF_POWER, sendData, 1, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    return (_lastStatus == MU60X_STATUS_SUCCESS);
}

bool ChafonMU60x::getRFPower(uint8_t* power) {
    if (power == nullptr) {
        return false;
    }

    uint8_t recvData[8];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_GET_RF_POWER, nullptr, 0, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    if (_lastStatus != MU60X_STATUS_SUCCESS) {
        return false;
    }

    // Parse RF power (Power)
    if (recvLen >= 1) {
        *power = recvData[0];
        return true;
    }

    return false;
}

bool ChafonMU60x::setFrequency(uint32_t startFreq, uint32_t endFreq) {
    uint8_t sendData[8];

    // Pack frequency values (in KHz) as 32-bit big-endian
    sendData[0] = (startFreq >> 24) & 0xFF;
    sendData[1] = (startFreq >> 16) & 0xFF;
    sendData[2] = (startFreq >> 8) & 0xFF;
    sendData[3] = startFreq & 0xFF;
    sendData[4] = (endFreq >> 24) & 0xFF;
    sendData[5] = (endFreq >> 16) & 0xFF;
    sendData[6] = (endFreq >> 8) & 0xFF;
    sendData[7] = endFreq & 0xFF;

    uint8_t recvData[8];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_SET_FREQUENCY, sendData, 8, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    return (_lastStatus == MU60X_STATUS_SUCCESS);
}

bool ChafonMU60x::getFrequency(uint32_t* startFreq, uint32_t* endFreq) {
    if (startFreq == nullptr || endFreq == nullptr) {
        return false;
    }

    uint8_t recvData[16];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_GET_FREQUENCY, nullptr, 0, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    if (_lastStatus != MU60X_STATUS_SUCCESS) {
        return false;
    }

    // Parse frequencies (Status + Start (4) + End (4))
    if (recvLen >= 9) {
        *startFreq = ((uint32_t)recvData[1] << 24) | ((uint32_t)recvData[2] << 16) |
                     ((uint32_t)recvData[3] << 8) | recvData[4];
        *endFreq = ((uint32_t)recvData[5] << 24) | ((uint32_t)recvData[6] << 16) |
                   ((uint32_t)recvData[7] << 8) | recvData[8];
        return true;
    }

    return false;
}

bool ChafonMU60x::inventory(TagInfo* tags, uint8_t maxTags, uint8_t* numTags) {
    if (tags == nullptr || numTags == nullptr) {
        _lastStatus = MU60X_STATUS_PTR_NULL;
        return false;
    }

    *numTags = 0;

    uint8_t recvData[MU60X_MAX_DATA_LENGTH];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_INVENTORY, nullptr, 0, recvData, sizeof(recvData), &recvLen)) {
        // Pending: To define error handling
        return false;
    }

    // Handle parsing of inventory response
    if (recvLen < 2) {
        // Not enough data for tag count
        _errorCode = (recvLen >= 1) ? recvData[0] : 0xFF;
        return false;
    }
    
    // Parse inventory response
    // Response format: NumTags + [Tag1 Data] + [Tag2 Data] + ...
    // Each tag: PC(2) + EPC(N) + RSSI(1) + Antenna(1)    

    // To define: Parsing logic for tags

    /*uint8_t tagCount = recvData[1];
    size_t offset = 2;

    for (uint8_t i = 0; i < tagCount && i < maxTags && offset < recvLen; i++) {
        if (offset + 2 > recvLen) break;

        // Read PC (Protocol Control)
        tags[i].pc = (recvData[offset] << 8) | recvData[offset + 1];
        offset += 2;

        // Calculate EPC length from PC
        uint8_t epcWords = (tags[i].pc >> 11) & 0x1F;
        tags[i].epcLen = epcWords * 2;

        if (offset + tags[i].epcLen > recvLen) break;

        // Read EPC
        memcpy(tags[i].epc, &recvData[offset], tags[i].epcLen);
        offset += tags[i].epcLen;

        // Read RSSI if available
        if (offset < recvLen) {
            tags[i].rssi = (int8_t)recvData[offset];
            offset++;
        }

        // Read Antenna if available
        if (offset < recvLen) {
            tags[i].antenna = recvData[offset];
            offset++;
        }

        (*numTags)++;
    } */

    return true;
}

bool ChafonMU60x::startRealTimeInventory()
{
    uint8_t recvData[MU60X_MAX_DATA_LENGTH];
    size_t recvLen = 0;
    uint8_t sendData[1] = {0x01}; // Start real-time inventory

    if (!sendAndReceive(MU60X_CMD_REAL_TIME_INVENTORY, sendData, 1, recvData, sizeof(recvData), &recvLen))
    {
        // Pending: To define error handling
        return false;
    }

    if (recvLen < 2) {
        // Not enough data for response
        _errorCode = (recvLen >= 1) ? recvData[0] : 0xFF;
        if (_errorCode != MU60X_COMMAND_SUCCESS) {            
            return false;
        } 
        _realTimeInventoryActive = true;
    }
    //realTimeInventoryHandler(nullptr, 0, nullptr);
    
    return _realTimeInventoryActive;
}

bool ChafonMU60x::stopRealTimeInventory() {
    uint8_t recvData[MU60X_MAX_DATA_LENGTH];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_STOP_INVENTORY, nullptr, 0, recvData, sizeof(recvData), &recvLen)) {
        // Pending: To define error handling
        return false;
    }

    _errorCode = (recvLen >= 1) ? recvData[0] : 0xFF;
    bool stopCommandSuccess = (_errorCode != MU60X_COMMAND_FAIL);

    _realTimeInventoryActive = stopCommandSuccess ? false : _realTimeInventoryActive;
    return _realTimeInventoryActive;
}

bool ChafonMU60x::realTimeInventoryHandler(TagInfo *tags, uint8_t maxTags, uint8_t *numTags) 
{
    // Cicle to read tags until no more are available
    bool moreTags = true;  // Flag to indicate if more tags are available
    uint16_t tagIndex = 0; // Index for tags array
    uint8_t recvData[MU60X_MAX_DATA_LENGTH];
    size_t recvLen = 0;
    TagInfo lastTag; // Store last read tag to avoid duplicates
    uint32_t currentTime = millis();
    while (moreTags && (millis() - currentTime < _sampleTime))
    {
        if (receiveResponse(MU60X_CMD_REAL_TIME_INVENTORY, recvData, sizeof(recvData), &recvLen))
        {
            if (recvLen > 4)
            {
                // Parse tag data
                if (tags != nullptr && tagIndex < maxTags)
                {
                    // Read antenna number
                    uint8_t antenna = recvData[0];

                    // Read PC (Protocol Control)
                    uint16_t pc = ((uint16_t)recvData[1] << 8) | recvData[2];

                    // Calculate EPC length from PC
                    uint8_t epcWords = (pc >> 11) & 0x1F;
                    uint8_t epcLen = epcWords * 2;

                    // Validate EPC length
                    if (epcWords == 0 || epcLen > MU60X_MAX_EPC_LENGTH)
                    {
                        _lastStatus = MU60X_STATUS_INCOMPLETE_RESPONSE;
                        return false;
                    }

                    // Ant(1) + PC(2) + EPC(epcLen) + RSSI(4) + Freq(3)
                    size_t neededLen = 1 + 2 + epcLen + 4 + 3;

                    if (recvLen < neededLen)
                    {
                        _lastStatus = MU60X_STATUS_INCOMPLETE_RESPONSE;
                        return false;
                    }

                    // Get RSSI (4 bytes) starting after Ant(1) + PC(2) + EPC(epcLen)
                    size_t rssiOffset = 1 + 2 + epcLen;
                    int32_t rssi = ((int32_t)recvData[rssiOffset] << 24) |
                                   ((int32_t)recvData[rssiOffset + 1] << 16) |
                                   ((int32_t)recvData[rssiOffset + 2] << 8) |
                                   (int32_t)recvData[rssiOffset + 3];

                    // Get Frequency (3 bytes) starting after Ant(1) + PC(2) + EPC(epcLen) + RSSI(4)
                    size_t freqOffset = rssiOffset + 4;
                    uint32_t freq = ((uint32_t)recvData[freqOffset] << 16) |
                                    ((uint32_t)recvData[freqOffset + 1] << 8) |
                                    (uint32_t)recvData[freqOffset + 2];

                    // Fill TagInfo structure
                    tags[tagIndex].antenna = antenna;
                    tags[tagIndex].pc = pc;
                    tags[tagIndex].epcLen = epcLen;
                    memcpy(tags[tagIndex].epc, &recvData[3], epcLen);
                    tags[tagIndex].rssi = rssi;
                    tags[tagIndex].freq = freq;

                    // Check for duplicate tag                   
                    uint8_t checkSumTags = calculateChecksum(&tags[tagIndex].epc[0], tags[tagIndex].epcLen);
                    uint8_t checkSumLastTag = calculateChecksum(&lastTag.epc[0], lastTag.epcLen);
                    if (checkSumTags != checkSumLastTag)
                    {
                        // New tag detected
                        memcpy(&lastTag, &tags[tagIndex], sizeof(TagInfo));
                        if (numTags != nullptr)
                        {
                            (*numTags)++;
                        }
                        tags[tagIndex].count == 0 ? tags[tagIndex].count = 1 : tags[tagIndex].count++;
                        tagIndex++;
                    } else {
                        for (uint8_t i = 0; i < tagIndex; i++) {
                            // If duplicate, increment count
                            uint8_t existingCheckSum = calculateChecksum(&tags[i].epc[0], tags[i].epcLen);
                            if (existingCheckSum == checkSumTags) {
                                tags[i].count++;
                                break;  
                            }                 
                        }
                    }
                }
            }
            else
            {
                moreTags = false; // No more tags available
            }     
        }
    }
    if (tagIndex == 0) {
        //_debugInterface->print("No hay tag presente...");
        return false;
    }
    return true;
}

bool ChafonMU60x::reset() {
    uint8_t recvData[8];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_RESET, nullptr, 0, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    // Not enough data for response
    _errorCode = (recvLen >= 1) ? recvData[0] : 0xFF;


    return (_errorCode == MU60X_COMMAND_SUCCESS);
}

bool ChafonMU60x::readTag(const uint8_t* epc, uint8_t epcLen, uint8_t bank,
                          uint32_t address, uint16_t wordCount, uint8_t* data,
                          const uint8_t* accessPwd) {
    if (epc == nullptr || data == nullptr || epcLen == 0) {
        return false;
    }

    uint8_t sendData[64];
    size_t index = 0;

    // EPC length
    sendData[index++] = epcLen;

    // EPC data
    memcpy(&sendData[index], epc, epcLen);
    index += epcLen;

    // Memory bank
    sendData[index++] = bank;

    // Start address (2 bytes, big-endian)
    sendData[index++] = (address >> 8) & 0xFF;
    sendData[index++] = address & 0xFF;

    // Word count
    sendData[index++] = wordCount;

    // Access password (4 bytes) - use zeros if not provided
    if (accessPwd != nullptr) {
        memcpy(&sendData[index], accessPwd, 4);
    } else {
        memset(&sendData[index], 0, 4);
    }
    index += 4;

    uint8_t recvData[MU60X_MAX_DATA_LENGTH];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_READ_TAG, sendData, index, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    if (_lastStatus != MU60X_STATUS_SUCCESS) {
        return false;
    }

    // Parse read response (Status + Data)
    if (recvLen > 1) {
        size_t dataLen = recvLen - 1;
        memcpy(data, &recvData[1], dataLen);
        return true;
    }

    return false;
}

bool ChafonMU60x::read6C(uint8_t memBank, uint32_t wordAdd, uint16_t wordCnt,
                        uint32_t password, uint8_t* outData,
                        uint16_t* outLen, uint8_t* outErrCode,
                        uint8_t* outAntId)
{
    if (outData == nullptr || outLen == nullptr) {
        return false;
    }

    uint8_t sendData[16];
    size_t index = 0;

    // MemBank (1)
    sendData[index++] = memBank;

    // WordAdd (4 bytes, big-endian)
    sendData[index++] = (wordAdd >> 24) & 0xFF;
    sendData[index++] = (wordAdd >> 16) & 0xFF;
    sendData[index++] = (wordAdd >> 8) & 0xFF;
    sendData[index++] = wordAdd & 0xFF;

    // WordCnt (2 bytes, big-endian)
    sendData[index++] = (wordCnt >> 8) & 0xFF;
    sendData[index++] = wordCnt & 0xFF;

    // Password (4 bytes, big-endian)
    sendData[index++] = (password >> 24) & 0xFF;
    sendData[index++] = (password >> 16) & 0xFF;
    sendData[index++] = (password >> 8) & 0xFF;
    sendData[index++] = password & 0xFF;

    uint8_t recvData[MU60X_MAX_DATA_LENGTH];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_READ_TAG, sendData, index,
                        recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    if (recvLen < 2) {
        return false;
    }

    // TagCount (big-endian)
    uint16_t tagCount = (recvData[0] << 8) | recvData[1];
    if (tagCount == 0) {
        return false;
    }

    if (recvLen < 3) {
        return false;
    }

    uint8_t dataLen = recvData[2];

    // Full success frame should contain: TagCount(2)+DataLen(1)+ReadData(dataLen)+ReadLen(2)+AntID(1)+ReadCount(1)
    size_t need = 3 + (size_t)dataLen + 2 + 1 + 1;
    if (recvLen < need)
        return false;

    // Copy ReadData only
    memcpy(outData, &recvData[3], dataLen);
    *outLen = dataLen;

    // Parse trailing fields
    uint16_t readLen = ((uint16_t)recvData[3 + dataLen] << 8) | recvData[3 + dataLen + 1];
    uint8_t antId = recvData[3 + dataLen + 2];
    uint8_t readCnt = recvData[3 + dataLen + 3];

    if (outAntId)
        *outAntId = antId;

    // En éxito NO hay ErrCode en este comando; si quieres, devuelve 0x10 como "OK" a tu capa superior.
    if (outErrCode)
        *outErrCode = 0x10;

    // (Opcional) si quieres exponer readLen/readCnt, agrega parámetros de salida.
    //(void)readLen;
    //(void)readCnt;

    return true;
}

bool ChafonMU60x::readPCandEPC(uint8_t* epc, uint16_t* epcWords)
{
    uint8_t buf[64];
    uint16_t len;
    uint8_t err, ant;

    // Leer PC (WordAdd=1, WordCnt=1)
    if (!read6C(0x01, 0x00000001, 0x0001, 0x00000000, buf, &len, &err, &ant)) {
        return false;
    }

    if (len < 4) return false;

    // buf contiene ReadData, arrancando en PC
    // [0..1]=PC, [2..]=EPC..., luego CRC(2)
    uint16_t pc = ((uint16_t)buf[0] << 8) | buf[1];
    uint16_t epcWordsLocal = (pc >> 11) & 0x1F;   // EPC length in WORDS
    *epcWords = epcWordsLocal;

    size_t epcBytes = (size_t)epcWordsLocal * 2;
    if (len < (2 + epcBytes + 2)) return false;  // PC + EPC + CRC mínimo

    memcpy(epc, &buf[2], epcBytes);
        
        
    // CRC está justo después del EPC
    uint8_t crc0 = buf[2 + epcBytes];
    uint8_t crc1 = buf[2 + epcBytes + 1];

    // LOG: imprime PC/EPC/CRC separados
    if (_debugInterface != nullptr && _debugEnabled) {
        _debugInterface->print("PC: ");
        _debugInterface->print((buf[0] < 16) ? "0" : ""); _debugInterface->print(buf[0], HEX); _debugInterface->print(" ");
        _debugInterface->print((buf[1] < 16) ? "0" : ""); _debugInterface->println(buf[1], HEX);

        _debugInterface->print("EPC: ");
        for (size_t i = 0; i < epcBytes; i++) {
            _debugInterface->print((epc[i] < 16) ? "0" : "");
            _debugInterface->print(epc[i], HEX);
            _debugInterface->print(i + 1 < epcBytes ? " " : "\n");
        }

        _debugInterface->print("CRC: ");
        _debugInterface->print((crc0 < 16) ? "0" : ""); _debugInterface->print(crc0, HEX); _debugInterface->print(" ");
        _debugInterface->print((crc1 < 16) ? "0" : ""); _debugInterface->println(crc1, HEX);
    }


    return true;

}

bool ChafonMU60x::selectByEPC(const uint8_t* epc, uint16_t epcBytes)
{
    if (!epc || epcBytes == 0) return false;

    // MaskLen en bits
    uint8_t maskLenBits = (uint8_t)(epcBytes * 8);

    // Payload 0x8D:
    // Enable(1)=0x01
    // SelParam(1)=0x41
    // Pointer(4)=0x00000020 (bit pointer al inicio del EPC)
    // MaskLen(1)=maskLenBits
    // Truncate(1)=0x01
    // Mask(n)=epc
    uint8_t sendData[64];
    size_t idx = 0;

    sendData[idx++] = 0x01; // Enable
    sendData[idx++] = 0x41; // SelParam (como ejemplo del PDF)

    // Pointer = 0x00000020 (big-endian)
    sendData[idx++] = 0x00;
    sendData[idx++] = 0x00;
    sendData[idx++] = 0x00;
    sendData[idx++] = 0x20;

    sendData[idx++] = maskLenBits; // MaskLen
    sendData[idx++] = 0x01;        // Truncate

    memcpy(&sendData[idx], epc, epcBytes);
    idx += epcBytes;

    uint8_t recvData[MU60X_MAX_DATA_LENGTH];
    size_t recvLen = 0;

    if (!sendAndReceive(0x8D, sendData, idx, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    // Respuesta típica: Data = ErrCode (1 byte), 0x10 = OK
    if (recvLen < 1) return false;
    return (recvData[0] == 0x10);
}

bool ChafonMU60x::clearSelect()
{
    // Payload 0x8D mínimo para deshabilitar:
    // Enable=0x00, resto en 0
    uint8_t sendData[8];
    size_t idx = 0;

    sendData[idx++] = 0x00; // Enable OFF
    sendData[idx++] = 0x00; // SelParam
    sendData[idx++] = 0x00; sendData[idx++] = 0x00; sendData[idx++] = 0x00; sendData[idx++] = 0x00; // Pointer
    sendData[idx++] = 0x00; // MaskLen
    sendData[idx++] = 0x00; // Truncate

    uint8_t recvData[MU60X_MAX_DATA_LENGTH];
    size_t recvLen = 0;

    if (!sendAndReceive(0x8D, sendData, idx, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }
    if (recvLen < 1) return false;
    return (recvData[0] == 0x10);
}

bool ChafonMU60x::readPCandEPCWithRetries(uint8_t* epc, uint16_t* epcWords,
                                         uint8_t retries, uint16_t delayMs)
{
    for (uint8_t i = 0; i < retries; i++) {
        if (readPCandEPC(epc, epcWords)) return true;
        delay(delayMs);
    }
    return false;
}



bool ChafonMU60x::writeTag(const uint8_t* epc, uint8_t epcLen, uint8_t bank,
                           uint32_t address, uint16_t wordCount, const uint8_t* data,
                           const uint8_t* accessPwd) {
    if (epc == nullptr || data == nullptr || epcLen == 0) {
        return false;
    }

    uint8_t sendData[128];
    size_t index = 0;

    // EPC length
    sendData[index++] = epcLen;

    // EPC data
    memcpy(&sendData[index], epc, epcLen);
    index += epcLen;

    // Memory bank
    sendData[index++] = bank;

    // Start address (2 bytes, big-endian)
    sendData[index++] = (address >> 8) & 0xFF;
    sendData[index++] = address & 0xFF;

    // Word count
    sendData[index++] = wordCount;

    // Data to write
    memcpy(&sendData[index], data, wordCount * 2);
    index += wordCount * 2;

    // Access password (4 bytes) - use zeros if not provided
    if (accessPwd != nullptr) {
        memcpy(&sendData[index], accessPwd, 4);
    } else {
        memset(&sendData[index], 0, 4);
    }
    index += 4;

    uint8_t recvData[16];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_WRITE_TAG, sendData, index, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    return (_lastStatus == MU60X_STATUS_SUCCESS);
}

bool ChafonMU60x::write6C(uint32_t password, uint8_t memBank, uint32_t wordAdd,
                         uint16_t wordCnt, const uint8_t* wordData,
                         uint8_t* outErrCode)
{
    if (!wordData || wordCnt == 0) return false;

    size_t dataBytes = (size_t)wordCnt * 2;

    // Password(4) + MemBank(1) + WordAdd(4) + WordCnt(2) + WordData(N)
    uint8_t sendData[128];
    size_t idx = 0;

    // Password (4 bytes, big-endian)
    sendData[idx++] = (password >> 24) & 0xFF;
    sendData[idx++] = (password >> 16) & 0xFF;
    sendData[idx++] = (password >> 8) & 0xFF;
    sendData[idx++] = password & 0xFF;

    // MemBank (1)
    sendData[idx++] = memBank;

    // WordAdd (4 bytes, big-endian)
    sendData[idx++] = (wordAdd >> 24) & 0xFF;
    sendData[idx++] = (wordAdd >> 16) & 0xFF;
    sendData[idx++] = (wordAdd >> 8) & 0xFF;
    sendData[idx++] = wordAdd & 0xFF;

    // WordCnt (2 bytes, big-endian)
    sendData[idx++] = (wordCnt >> 8) & 0xFF;
    sendData[idx++] = wordCnt & 0xFF;

    // WordData
    memcpy(&sendData[idx], wordData, dataBytes);
    idx += dataBytes;

    uint8_t recvData[MU60X_MAX_DATA_LENGTH];
    size_t recvLen = 0;

    if (!sendAndReceive(0x82, sendData, idx, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    // Respuesta típica: Data = ErrCode (1 byte), 0x10 OK
    if (recvLen < 1) return false;

    
    // Caso A: respuesta corta => Data = ErrCode (1 byte)
    if (recvLen == 1) {
        if (outErrCode) *outErrCode = recvData[0];
        return (recvData[0] == 0x10);
    }

    // Caso B: respuesta larga => TagCount(2) + DataLen(1) + (PC+EPC+CRC) + ErrCode(1) + AntID(1)
    if (recvLen < 2 + 1 + 2 + 2 + 1 + 1) return false; // mínimo: TagCount+DataLen+PC+CRC+Err+Ant

    uint16_t tagCount = ((uint16_t)recvData[0] << 8) | recvData[1];
    uint8_t  dataLen  = recvData[2];

    // Validación básica
    size_t need = 2 + 1 + (size_t)dataLen + 1 + 1;  // TagCount + DataLen + Data + ErrCode + AntID
    if (recvLen < need) return false;

    // ErrCode está inmediatamente después del bloque Data (PC+EPC+CRC)
    uint8_t errCode = recvData[3 + dataLen];
    uint8_t antId   = recvData[3 + dataLen + 1];

    (void)tagCount;
    (void)antId;

    if (outErrCode) *outErrCode = errCode;
    return (errCode == 0x10);
}

bool ChafonMU60x::writeEPCStable(const uint8_t* newEpc, uint16_t epcBytes,
                                 uint8_t maxRetries, uint16_t retryDelayMs,
                                 uint8_t* outErrCode)
{
    if (!newEpc || epcBytes == 0) return false;

    stopRealTimeInventory();
    delay(30);

    uint8_t curEpc[32];
    uint16_t epcWords = 0;

    // Lee EPC actual con retries (evita 0x81=0x32 intermitente)
    if (!readPCandEPCWithRetries(curEpc, &epcWords, 6, retryDelayMs)) return false;

    uint16_t expectedBytes = (uint16_t)(epcWords * 2);
    if (expectedBytes != epcBytes) return false; // misma longitud

    uint16_t delayMs = retryDelayMs;

    for (uint8_t i = 0; i < maxRetries; i++) {

        // Select por EPC actual (viejo)
        if (!selectByEPC(curEpc, epcBytes)) {
            delay(delayMs);
            delayMs = (uint16_t)min((int)delayMs * 2, 500);
            continue;
        }

        // Pre-read con retries: garantiza que el tag está “enganchado”
        uint8_t preEpc[32];
        uint16_t preWords = 0;
        if (!readPCandEPCWithRetries(preEpc, &preWords, 4, delayMs)) {
            delay(delayMs);
            delayMs = (uint16_t)min((int)delayMs * 2, 500);
            continue;
        }
        if (preWords != epcWords || memcmp(preEpc, curEpc, epcBytes) != 0) {
            delay(delayMs);
            delayMs = (uint16_t)min((int)delayMs * 2, 500);
            continue;
        }

        // Write
        uint8_t err = 0xFF;
        bool okW = write6C(0x00000000, 0x01, 0x00000002, epcWords, newEpc, &err);
        if (outErrCode) *outErrCode = err;

        delay(delayMs);

        // Si write devolvió OK, refresca selección al EPC NUEVO
        // (si no lo haces, el select queda apuntando al EPC viejo y se vuelve inestable)
        if (okW && err == 0x10) {
            clearSelect();
            delay(20);
            selectByEPC(newEpc, epcBytes);
            delay(20);
        }

        // Verify: leer con retries y comparar
        uint8_t afterEpc[32];
        uint16_t afterWords = 0;
        if (readPCandEPCWithRetries(afterEpc, &afterWords, 6, delayMs)) {
            if (afterWords == epcWords && memcmp(afterEpc, newEpc, epcBytes) == 0) {
                if (outErrCode) *outErrCode = 0x10;
                return true;
            }
        }

        // Si write reportó OK pero la verificación falló por lectura intermitente,
        // vuelve a leer “actual” para re-enganchar y continúa
        readPCandEPCWithRetries(curEpc, &epcWords, 3, delayMs);

        delayMs = (uint16_t)min((int)delayMs * 2, 500);
    }

    return false;
}




bool ChafonMU60x::setBeeper(uint8_t mode) {
    uint8_t sendData[1] = { mode };
    uint8_t recvData[8];
    size_t recvLen = 0;

    if (!sendAndReceive(MU60X_CMD_SET_BEEPER, sendData, 1, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    return (_lastStatus == MU60X_STATUS_SUCCESS);
}

bool ChafonMU60x::getBeeper(uint8_t* mode) {
    if (mode == nullptr) {
        return false;
    }

    uint8_t recvData[8];
    size_t recvLen = 0;       
    if (!sendAndReceive(MU60X_CMD_GET_BEEPER, nullptr, 0, recvData, sizeof(recvData), &recvLen)) {
        return false;
    }

    if (_lastStatus != MU60X_STATUS_SUCCESS) {
        return false;
    }

    // Parse beeper mode (Status + Mode)
    if (recvLen >= 2) {
        *mode = recvData[1];
        return true;
    }

    return false;
}

void ChafonMU60x::printHexBuffer(const uint8_t* buf, size_t len) {
    if (_debugInterface == nullptr) {
        return;
    }
    for (size_t i = 0; i < len; i++) {
        if (buf[i] < 0x10) {
            _debugInterface->print('0');   // leading zero
        }
        _debugInterface->print(buf[i], HEX);
        _debugInterface->print(' ');
    }
    _debugInterface->println();
}

const char* ChafonMU60x::getLastStatusString() const {
    switch (_lastStatus) {
        case MU60X_STATUS_SUCCESS:
            return "SUCCESS: Command executed successfully";
        case MU60X_STATUS_CHECKSUM_ERROR:
            return "CHECKSUM_ERROR: Response checksum verification failed";
        case MU60X_STATUS_NO_RESPONSE:
            return "NO_RESPONSE: Timeout waiting for response header";
        case MU60X_STATUS_NO_PAYLOAD:
            return "NO_PAYLOAD: Timeout waiting for payload length";
        case MU60X_STATUS_INCOMPLETE_RESPONSE:
            return "INCOMPLETE_RESPONSE: Timeout or incomplete packet received";
        case MU60X_STATUS_INVALID_CMD:
            return "INVALID_CMD: Response command does not match expected";
        case MU60X_STATUS_INVALID_ADDR:
            return "INVALID_ADDR: Response address does not match reader address";
        case MU60X_STATUS_SEND_COMMAND_FAIL:
            return "SEND_COMMAND_FAIL: Failed to send command to reader";
        case MU60X_STATUS_PTR_NULL:
            return "PTR_NULL: Null pointer provided";
        default:
            return "UNKNOWN_STATUS: Unknown status code";
    }
}

const char* ChafonMU60x::getLastErrorCodeString() const {
    switch (_errorCode) {
        case MU60X_COMMAND_SUCCESS:
            return "0x10: Command was successfully completed";
        case MU60X_COMMAND_FAIL:
            return "0x11: Command execution failed";
        case MU60X_CUSTOM_INVENTORY_COMPLETE:
            return "0x12: Customized inventory is complete";
        case MU60X_FAST_SW_ANT_INV_COMPLETE:
            return "0x13: Multiple antenna polling is complete";
        case MU60X_MCU_RESET_ERROR:
            return "0x20: CPU reset error";
        case MU60X_CW_ON_ERROR:
            return "0x21: Open CW error";
        case MU60X_ANTENNA_MISSING_ERROR:
            return "0x22: Antenna is not connected";
        case MU60X_WRITE_FLASH_ERROR:
            return "0x23: Flash write error";
        case MU60X_READ_FLASH_ERROR:
            return "0x24: Flash read error";
        case MU60X_SET_OUT_PWR_ERROR:
            return "0x25: Transmit power is set incorrectly";
        case MU60X_TAG_INVENTORY_ERROR:
            return "0x31: Inventory tag error";
        case MU60X_TAG_READ_ERROR:
            return "0x32: Read the tag incorrectly";
        case MU60X_TAG_WRITE_ERROR:
            return "0x33: Tagging error";
        case MU60X_TAG_LOCK_ERROR:
            return "0x34: Lock tag is incorrect";
        case MU60X_TAG_KILL_ERROR:
            return "0x35: Inactivated tag is incorrect";
        case MU60X_NO_TAG_ERROR:
            return "0x36: Tag is not operable";
        case MU60X_INV_OK_BUT_ACC_FAIL:
            return "0x37: Successful inventory but access failed";
        case MU60X_ACCESS_PWD_ERROR:
            return "0x40: Access tag is incorrect or access password is incorrect";
        case MU60X_PARAMETER_INVALID:
            return "0x41: Invalid parameter";
        case MU60X_PARM_INV_WORDCOUNT_TOO_LONG:
            return "0x42: WordCnt parameter exceeds the specified length";
        case MU60X_PARM_INV_MEMBANK_OVERFLOW:
            return "0x43: MemBank parameter exceeds the range";
        case MU60X_PARM_INV_LOCK_REG_OVERFLOW:
            return "0x44: Lock data area parameter is out of range";
        case MU60X_PARM_INV_LOCK__ACTION_OUTRANGE:
            return "0x45: Lock Action parameter is out of range";
        case MU60X_PARM_READER_ADDRESS_INVALID:
            return "0x46: Reader address is invalid";
        case MU60X_PARM_INV_ANT_ID_OUTRANGE:
            return "0x47: Antenna_id exceeds the range";
        case MU60X_PARM_INV_OUTPUT_PWR_OUTRANGE:
            return "0x48: Output power parameter is out of range";
        case MU60X_PARM_INV_FREQ_REG_OUTRANGE:
            return "0x49: RF specification area parameter is out of range";
        case MU60X_PARM_INV_BAUDRATE_OUTRANGE:
            return "0x4A: Baud rate parameter is out of range";
        case MU60X_PARM_EPC_MATCH_LEN_TOO_LONG:
            return "0x4C: EPC matching length exceeds the limit";
        case MU60X_PARM_EPC_MATCH_LEN_ERROR:
            return "0x4D: EPC matching length is incorrect";
        case MU60X_PARM_INV_EPC_MATCH_MODE:
            return "0x4E: EPC matching parameters are out of range";
        case MU60X_PARM_INV_FREQ_RANGE:
            return "0x4F: Frequency range setting parameter is incorrect";
        case MU60X_FAIL_TO_GET_RN16:
            return "0x50: Cannot receive the RN16 from tag";
        case MU60X_RF_CHIP_FAIL_TO_RESPONSE:
            return "0x53: RF chip is not responsive";
        case MU60X_FAIL_TO_ACHV_DESIRED_OUTPUT_PWR:
            return "0x54: Output does not reach the specified output power";
        case MU60X_COPYRIGHT_AUTH_FAIL:
            return "0x55: Copyright certification was not passed";
        case MU60X_SPECTRUM_REGULATION_ERROR:
            return "0x56: Spectrum specification setting is incorrect";
        case MU60X_OUTPUT_PWR_TOO_LOW:
            return "0x57: Output power is too low";
        case MU60X_GB_SM7_DOUBLE_IDENTIFY_FAILED:
            return "0x58: National standard bidirectional authentication failed";
        case MU60X_GB_SM7_DOUBLE_IDENTIFY_SUCCESS:
            return "0x59: National standard bidirectional authentication succeeded";
        case MU60X_GB_TAG_BE_SHORT_OF_POWER:
            return "0x60: Tag power is insufficient";
        case MU60X_GB_TAG_PERMISSION_ERROR:
            return "0x61: Insufficient authority";
        case MU60X_GB_TAG_MEMORY_OVER_LIMIT:
            return "0x62: Memory area exceeded";
        case MU60X_GB_TAG_MEMORY_LOCKED:
            return "0x63: Memory is locked";
        case MU60X_GB_TAG_PWS_ERROR:
            return "0x64: Password error";
        case MU60X_GB_IDENTIFY_ERROR:
            return "0x65: Authentication failed";
        case MU60X_GB_UNNOWN_ERROR:
            return "0x66: Unknown error";
        case MU60X_DEFAULT_ERROR:
            return "0xFF: Default error code";
        default:
            return "UNKNOWN_ERROR: Unknown error code";
    }
}

uint32_t ChafonMU60x::getIdFromEPC (TagInfo tag, size_t epcLen) {
    // Extract ID from EPC (last 31 bits)
    uint32_t id = 0;
    if (epcLen < 4) {
        return 0; // EPC too short to contain ID
    }
    for (size_t i = 0; i < epcLen && i < 4; i++) {
        id = (id << 8) | tag.epc[epcLen - 4 + i];
    }
    id = id & 0x7FFFFFFF; // Keep only the lower 31 bits
    return id;
}

void ChafonMU60x::emptyBuffer() {
    while (_interface->available() > 0) {
        _interface->read();
    }
}