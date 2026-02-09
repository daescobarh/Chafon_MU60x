/**
 * @file MU60xInterface.h
 * @brief Abstract interface for MU60x series UHF RFID reader communication
 * @version 1.0.0
 * @date 2026-01-07
 *
 * This abstract class defines the communication interface for the MU60x series
 * UHF RFID readers. It allows for multiple communication protocols (UART, I2C, SPI)
 * to be used with the same high-level API.
 */

#ifndef MU60X_INTERFACE_H
#define MU60X_INTERFACE_H

#include <Arduino.h>

/**
 * @class MU60xInterface
 * @brief Abstract base class for MU60x communication interface
 *
 * This class defines the interface that all communication implementations
 * (Serial, I2C, SPI) must implement to work with the ChalonMU60x library.
 */
class MU60xInterface {
public:
    virtual ~MU60xInterface() {}

    /**
     * @brief Initialize the communication interface
     * @return true if initialization was successful, false otherwise
     */
    virtual bool begin() = 0;

    /**
     * @brief Close the communication interface
     */
    virtual void end() = 0;

    /**
     * @brief Write a single byte to the interface
     * @param data The byte to write
     * @return Number of bytes written (1 on success, 0 on failure)
     */
    virtual size_t write(uint8_t data) = 0;

    /**
     * @brief Write multiple bytes to the interface
     * @param buffer Pointer to the data buffer
     * @param length Number of bytes to write
     * @return Number of bytes written
     */
    virtual size_t write(const uint8_t* buffer, size_t length) = 0;

    /**
     * @brief Read a single byte from the interface
     * @return The byte read, or -1 if no data is available
     */
    virtual int read() = 0;

    /**
     * @brief Read multiple bytes from the interface
     * @param buffer Pointer to the buffer where data will be stored
     * @param length Maximum number of bytes to read
     * @return Number of bytes actually read
     */
    virtual size_t readBytes(uint8_t* buffer, size_t length) = 0;

    /**
     * @brief Check if data is available to read
     * @return Number of bytes available
     */
    virtual int available() = 0;

    /**
     * @brief Flush the input buffer
     */
    virtual void flush() = 0;

    /**
     * @brief Peek at the next byte without removing it from the buffer
     * @return The next byte, or -1 if no data is available
     */
    virtual int peek() = 0;

    /**
     * @brief Set timeout for read operations
     * @param timeout Timeout in milliseconds
     */
    virtual void setTimeout(unsigned long timeout) = 0;

    // Print functions (similar to Arduino Print class)
    /**
     * @brief Print a string
     * @param str String to print
     * @return Number of bytes written
     */
    virtual size_t print(const char* str) = 0;

    /**
     * @brief Print a string from Flash memory (F macro)
     * @param str String to print
     * @return Number of bytes written
     */
    virtual size_t print(const __FlashStringHelper* str) = 0;

    /**
     * @brief Print a single character
     * @param c Character to print
     * @return Number of bytes written
     */
    virtual size_t print(char c) = 0;

    /**
     * @brief Print an unsigned char as a number
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    virtual size_t print(unsigned char n, int base = DEC) = 0;

    /**
     * @brief Print an integer
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    virtual size_t print(int n, int base = DEC) = 0;

    /**
     * @brief Print an unsigned integer
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    virtual size_t print(unsigned int n, int base = DEC) = 0;

    /**
     * @brief Print a long integer
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    virtual size_t print(long n, int base = DEC) = 0;

    /**
     * @brief Print an unsigned long integer
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    virtual size_t print(unsigned long n, int base = DEC) = 0;

    /**
     * @brief Print a double/float
     * @param n Number to print
     * @param digits Number of decimal places (default: 2)
     * @return Number of bytes written
     */
    virtual size_t print(double n, int digits = 2) = 0;

    /**
     * @brief Print a string followed by newline
     * @param str String to print
     * @return Number of bytes written
     */
    virtual size_t println(const char* str) = 0;

    /**
     * @brief Print a string from Flash memory followed by newline
     * @param str String to print
     * @return Number of bytes written
     */
    virtual size_t println(const __FlashStringHelper* str) = 0;

    /**
     * @brief Print a single character followed by newline
     * @param c Character to print
     * @return Number of bytes written
     */
    virtual size_t println(char c) = 0;

    /**
     * @brief Print an unsigned char as a number followed by newline
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    virtual size_t println(unsigned char n, int base = DEC) = 0;

    /**
     * @brief Print an integer followed by newline
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    virtual size_t println(int n, int base = DEC) = 0;

    /**
     * @brief Print an unsigned integer followed by newline
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    virtual size_t println(unsigned int n, int base = DEC) = 0;

    /**
     * @brief Print a long integer followed by newline
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    virtual size_t println(long n, int base = DEC) = 0;

    /**
     * @brief Print an unsigned long integer followed by newline
     * @param n Number to print
     * @param base Base for number conversion (default: DEC)
     * @return Number of bytes written
     */
    virtual size_t println(unsigned long n, int base = DEC) = 0;

    /**
     * @brief Print a double/float followed by newline
     * @param n Number to print
     * @param digits Number of decimal places (default: 2)
     * @return Number of bytes written
     */
    virtual size_t println(double n, int digits = 2) = 0;

    /**
     * @brief Print just a newline
     * @return Number of bytes written
     */
    virtual size_t println() = 0;
};

#endif // MU60X_INTERFACE_H
