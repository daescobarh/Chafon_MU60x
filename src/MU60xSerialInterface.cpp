/**
 * @file MU60xSerialInterface.cpp
 * @brief Implementation of Serial interface for MU60x
 * @version 1.0.0
 * @date 2026-01-07
 */

#include "MU60xSerialInterface.h"

MU60xSerialInterface::MU60xSerialInterface(Stream& serial, uint32_t baudRate)
    : _serial(serial), _baudRate(baudRate), _timeout(1000) {
}

bool MU60xSerialInterface::begin() {
    // Note: For HardwareSerial, begin() should be called externally
    // This implementation assumes the serial port is already initialized
    // or will check if it's a HardwareSerial type and initialize it

    /*#if defined(HAVE_HWSERIAL0) || defined(HAVE_HWSERIAL1) || defined(HAVE_HWSERIAL2) || defined(HAVE_HWSERIAL3)
    // Try to cast to HardwareSerial to call begin if needed
    HardwareSerial* hwSerial = dynamic_cast<HardwareSerial*>(&_serial);
    if (hwSerial != nullptr) {
        hwSerial->begin(_baudRate);
        hwSerial->setTimeout(_timeout);
    }
    #endif*/

    return true;
}

void MU60xSerialInterface::end() {
    /*#if defined(HAVE_HWSERIAL0) || defined(HAVE_HWSERIAL1) || defined(HAVE_HWSERIAL2) || defined(HAVE_HWSERIAL3)
    HardwareSerial* hwSerial = dynamic_cast<HardwareSerial*>(&_serial);
    if (hwSerial != nullptr) {
        hwSerial->end();
    }
    #endif*/
}

size_t MU60xSerialInterface::write(uint8_t data) {
    return _serial.write(data);
}

size_t MU60xSerialInterface::write(const uint8_t* buffer, size_t length) {
    return _serial.write(buffer, length);
}

int MU60xSerialInterface::read() {
    return _serial.read();
}

size_t MU60xSerialInterface::readBytes(uint8_t* buffer, size_t length) {
    return _serial.readBytes(buffer, length);
}

int MU60xSerialInterface::available() {
    return _serial.available();
}

void MU60xSerialInterface::flush() {
    #if ARDUINO >= 10600
    // Arduino 1.0.6+ changed flush() to wait for outgoing data
    // We want to clear the input buffer instead
    while (_serial.available() > 0) {
        _serial.read();
    }
    #else
    _serial.flush();
    #endif
}

int MU60xSerialInterface::peek() {
    return _serial.peek();
}

void MU60xSerialInterface::setTimeout(unsigned long timeout) {
    _timeout = timeout;
    // Note: Not all Stream types support setTimeout
    // This is a best-effort implementation
}

// Print functions implementation
size_t MU60xSerialInterface::print(const char* str) {
    if (str == nullptr) return 0;
    return write((const uint8_t*)str, strlen(str));
}

size_t MU60xSerialInterface::print(const __FlashStringHelper* str) {
    const char* p = (const char*)str;
    size_t n = 0;
    while (pgm_read_byte(p) != 0) {
        n += write(pgm_read_byte(p++));
    }
    return n;
}

size_t MU60xSerialInterface::print(char c) {
    return write((uint8_t)c);
}

size_t MU60xSerialInterface::print(unsigned char n, int base) {
    return printNumber(n, base);
}

size_t MU60xSerialInterface::print(int n, int base) {
    if (base == DEC && n < 0) {
        size_t t = write('-');
        return printNumber(-n, base) + t;
    }
    return printNumber(n, base);
}

size_t MU60xSerialInterface::print(unsigned int n, int base) {
    return printNumber(n, base);
}

size_t MU60xSerialInterface::print(long n, int base) {
    if (base == DEC && n < 0) {
        size_t t = write('-');
        return printNumber(-n, base) + t;
    }
    return printNumber(n, base);
}

size_t MU60xSerialInterface::print(unsigned long n, int base) {
    return printNumber(n, base);
}

size_t MU60xSerialInterface::print(double n, int digits) {
    return printFloat(n, digits);
}

// Println functions implementation
size_t MU60xSerialInterface::println(const char* str) {
    size_t n = print(str);
    n += write('\r');
    n += write('\n');
    return n;
}

size_t MU60xSerialInterface::println(const __FlashStringHelper* str) {
    size_t n = print(str);
    n += write('\r');
    n += write('\n');
    return n;
}

size_t MU60xSerialInterface::println(char c) {
    size_t n = print(c);
    n += write('\r');
    n += write('\n');
    return n;
}

size_t MU60xSerialInterface::println(unsigned char n, int base) {
    size_t t = print(n, base);
    t += write('\r');
    t += write('\n');
    return t;
}

size_t MU60xSerialInterface::println(int n, int base) {
    size_t t = print(n, base);
    t += write('\r');
    t += write('\n');
    return t;
}

size_t MU60xSerialInterface::println(unsigned int n, int base) {
    size_t t = print(n, base);
    t += write('\r');
    t += write('\n');
    return t;
}

size_t MU60xSerialInterface::println(long n, int base) {
    size_t t = print(n, base);
    t += write('\r');
    t += write('\n');
    return t;
}

size_t MU60xSerialInterface::println(unsigned long n, int base) {
    size_t t = print(n, base);
    t += write('\r');
    t += write('\n');
    return t;
}

size_t MU60xSerialInterface::println(double n, int digits) {
    size_t t = print(n, digits);
    t += write('\r');
    t += write('\n');
    return t;
}

size_t MU60xSerialInterface::println() {
    size_t n = write('\r');
    n += write('\n');
    return n;
}

// Helper functions
size_t MU60xSerialInterface::printNumber(unsigned long n, uint8_t base) {
    char buf[8 * sizeof(long) + 1]; // Enough space for base 2
    char *str = &buf[sizeof(buf) - 1];

    *str = '\0';

    // Prevent crash if base is invalid
    if (base < 2) base = 10;

    do {
        char c = n % base;
        n /= base;
        *--str = c < 10 ? c + '0' : c + 'A' - 10;
    } while (n);

    return write((const uint8_t*)str, strlen(str));
}

size_t MU60xSerialInterface::printFloat(double number, uint8_t digits) {
    size_t n = 0;

    if (isnan(number)) return print("nan");
    if (isinf(number)) return print("inf");
    if (number > 4294967040.0) return print("ovf");  // constant determined empirically
    if (number <-4294967040.0) return print("ovf");  // constant determined empirically

    // Handle negative numbers
    if (number < 0.0) {
        n += write('-');
        number = -number;
    }

    // Round correctly so that print(1.999, 2) prints as "2.00"
    double rounding = 0.5;
    for (uint8_t i = 0; i < digits; ++i) {
        rounding /= 10.0;
    }

    number += rounding;

    // Extract the integer part and print it
    unsigned long int_part = (unsigned long)number;
    double remainder = number - (double)int_part;
    n += printNumber(int_part, DEC);

    // Print the decimal point, but only if there are digits beyond
    if (digits > 0) {
        n += write('.');
    }

    // Extract digits from the remainder one at a time
    while (digits-- > 0) {
        remainder *= 10.0;
        unsigned int toPrint = (unsigned int)remainder;
        n += printNumber(toPrint, DEC);
        remainder -= toPrint;
    }

    return n;
}
