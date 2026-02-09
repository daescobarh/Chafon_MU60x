/**
 * @file MU60xSerialInterface.h
 * @brief Serial (UART) interface implementation for MU60x series
 * @version 1.0.0
 * @date 2026-01-07
 */

#ifndef MU60X_SERIAL_INTERFACE_H
#define MU60X_SERIAL_INTERFACE_H

#include <Arduino.h>
#include "MU60xInterface.h"

/**
 * @class MU60xSerialInterface
 * @brief Serial/UART communication implementation for MU60x readers
 *
 * This class implements the MU60xInterface for UART communication.
 * It can work with any HardwareSerial or SoftwareSerial stream.
 */
class MU60xSerialInterface : public MU60xInterface {
public:
    /**
     * @brief Constructor
     * @param serial Reference to the serial port to use
     * @param baudRate Baud rate for communication (default: 115200)
     */
    MU60xSerialInterface(Stream& serial, uint32_t baudRate = 115200);

    /**
     * @brief Initialize the serial interface
     * @return true if initialization was successful, false otherwise
     */
    bool begin() override;

    /**
     * @brief Close the serial interface
     */
    void end() override;

    /**
     * @brief Write a single byte to the serial port
     * @param data The byte to write
     * @return Number of bytes written
     */
    size_t write(uint8_t data) override;

    /**
     * @brief Write multiple bytes to the serial port
     * @param buffer Pointer to the data buffer
     * @param length Number of bytes to write
     * @return Number of bytes written
     */
    size_t write(const uint8_t* buffer, size_t length) override;

    /**
     * @brief Read a single byte from the serial port
     * @return The byte read, or -1 if no data is available
     */
    int read() override;

    /**
     * @brief Read multiple bytes from the serial port
     * @param buffer Pointer to the buffer where data will be stored
     * @param length Maximum number of bytes to read
     * @return Number of bytes actually read
     */
    size_t readBytes(uint8_t* buffer, size_t length) override;

    /**
     * @brief Check if data is available to read
     * @return Number of bytes available
     */
    int available() override;

    /**
     * @brief Flush the input buffer
     */
    void flush() override;

    /**
     * @brief Peek at the next byte without removing it
     * @return The next byte, or -1 if no data is available
     */
    int peek() override;

    /**
     * @brief Set timeout for read operations
     * @param timeout Timeout in milliseconds
     */
    void setTimeout(unsigned long timeout) override;

    // Print functions (similar to Arduino Print class)
    /**
     * @brief Print a string
     * @param str String to print
     * @return Number of bytes written
     */
    size_t print(const char* str) override;

    /**
     * @brief Print a string from Flash memory (F macro)
     * @param str String to print
     * @return Number of bytes written
     */
    size_t print(const __FlashStringHelper* str) override;

    /**
     * @brief Print a single character
     * @param c Character to print
     * @return Number of bytes written
     */
    size_t print(char c) override;

    /**
     * @brief Print an unsigned char as a number
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    size_t print(unsigned char n, int base = DEC) override;

    /**
     * @brief Print an integer
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    size_t print(int n, int base = DEC) override;

    /**
     * @brief Print an unsigned integer
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    size_t print(unsigned int n, int base = DEC) override;

    /**
     * @brief Print a long integer
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    size_t print(long n, int base = DEC) override;

    /**
     * @brief Print an unsigned long integer
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    size_t print(unsigned long n, int base = DEC) override;

    /**
     * @brief Print a double/float
     * @param n Number to print
     * @param digits Number of decimal places (default: 2)
     * @return Number of bytes written
     */
    size_t print(double n, int digits = 2) override;

    /**
     * @brief Print a string followed by newline
     * @param str String to print
     * @return Number of bytes written
     */
    size_t println(const char* str) override;

    /**
     * @brief Print a string from Flash memory followed by newline
     * @param str String to print
     * @return Number of bytes written
     */
    size_t println(const __FlashStringHelper* str) override;

    /**
     * @brief Print a single character followed by newline
     * @param c Character to print
     * @return Number of bytes written
     */
    size_t println(char c) override;

    /**
     * @brief Print an unsigned char as a number followed by newline
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    size_t println(unsigned char n, int base = DEC) override;

    /**
     * @brief Print an integer followed by newline
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    size_t println(int n, int base = DEC) override;

    /**
     * @brief Print an unsigned integer followed by newline
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    size_t println(unsigned int n, int base = DEC) override;

    /**
     * @brief Print a long integer followed by newline
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    size_t println(long n, int base = DEC) override;

    /**
     * @brief Print an unsigned long integer followed by newline
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    size_t println(unsigned long n, int base = DEC) override;

    /**
     * @brief Print a double/float followed by newline
     * @param n Number to print
     * @param digits Number of decimal places (default: 2)
     * @return Number of bytes written
     */
    size_t println(double n, int digits = 2) override;

    /**
     * @brief Print just a newline
     * @return Number of bytes written
     */
    size_t println() override;

private:
    Stream& _serial;
    uint32_t _baudRate;
    unsigned long _timeout;

    /**
     * @brief Helper function to print a number in the specified base
     * @param n Number to print
     * @param base Base for number conversion
     * @return Number of bytes written
     */
    size_t printNumber(unsigned long n, uint8_t base);

    /**
     * @brief Helper function to print a float/double
     * @param n Number to print
     * @param digits Number of decimal places
     * @return Number of bytes written
     */
    size_t printFloat(double n, uint8_t digits);
};

#endif // MU60X_SERIAL_INTERFACE_H
