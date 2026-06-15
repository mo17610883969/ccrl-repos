// I2Cdev library collection - HTU21D I2C device class header file
// Based on MEAS HTU21D HPC199_2 HTU321(F) datasheet, October 2013
// 2016-03-24 by https://github.com/eadf
// Updates should (hopefully) always be available at https://github.com/jrowberg/i2cdevlib
//
// Changelog:
//     2016-03-24 - initial release

/* ============================================
I2Cdev device library code is placed under the MIT license
Copyright (c) 2016 Eadf, Jeff Rowberg

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
===============================================
*/

#include "HTU21D.h"


/** Default constructor, uses default I2C address.
 * @see HTU21D_DEFAULT_ADDRESS
 */
HTU21D::HTU21D() {
    devAddr = HTU21D_DEFAULT_ADDRESS;
}

/** Power on and prepare for general usage.
 * This operation calls reset() on the HTU21D device and it takes at least 15milliseconds.
 */
void HTU21D::initialize() {
    reset();
}

/** Verify the I2C connection.
 * Make sure the device is connected and responds as expected.
 * This operation calls reset() on the HTU21D device and it takes at least 15milliseconds.
 * @return True if connection is valid, false otherwise
 */
bool HTU21D::testConnection() {
    reset();
    buffer[0] = 0;
    I2Cdev::readByte(devAddr, HTU21D_READ_USER_REGISTER, buffer);
    return buffer[0] == 0x2;
}

/** Computes the CRC-8 checksum used by the HTU21D.
 * Polynomial x^8 + x^5 + x^4 + 1 (0x131), initialization 0x00, MSB first,
 * as specified in the HTU21D datasheet.
 * @param data Pointer to the data bytes the checksum is calculated over.
 * @param length Number of data bytes.
 * @return The computed CRC-8 checksum.
 */
static uint8_t HTU21D_crc8(const uint8_t *data, uint8_t length) {
    uint8_t crc = 0;
    for (uint8_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 0x80) {
                crc = (uint8_t)((crc << 1) ^ 0x31);
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

/** Reads and returns the temperature, validating the CRC-8 checksum.
 * @return The measured temperature, or NaN if the read or CRC check failed.
 */
float HTU21D::getTemperature() {
    // In hold-master mode the sensor returns 3 bytes: MSB, LSB and CRC-8.
    uint8_t data[3] = {0};
    if (3!=I2Cdev::readBytes(devAddr, HTU21D_RA_TEMPERATURE, 3, data)){
        return NAN;
    }
    // Verify the CRC-8 checksum over the two data bytes (before masking).
    if (HTU21D_crc8(data, 2) != data[2]) {
        return NAN;
    }
    uint16_t t = ((uint16_t)data[0] << 8) | data[1];
    // clear the status bits (bit0 & bit1) and calculate the temperature
    // as per the formula in the datasheet
    return ((float)(t&0xFFFC))*175.72/65536.0-46.85;
}

/** Reads and returns the humidity, validating the CRC-8 checksum.
 * @return The measured humidity, or NaN if the read or CRC check failed.
 */
float HTU21D::getHumidity() {
    // In hold-master mode the sensor returns 3 bytes: MSB, LSB and CRC-8.
    uint8_t data[3] = {0};
    if (3!=I2Cdev::readBytes(devAddr, HTU21D_RA_HUMIDITY, 3, data)){
        return NAN;
    }
    // Verify the CRC-8 checksum over the two data bytes (before masking).
    if (HTU21D_crc8(data, 2) != data[2]) {
        return NAN;
    }
    uint16_t t = ((uint16_t)data[0] << 8) | data[1];
    // clear the status bits (bit0 & bit1) and calculate the humidity
    // as per the formula in the datasheet
    return ((float)(t&0xFFFC))*125.0/65536.0-6.0;
}

/** Does a soft reset of the HTU21D
 * This operation takes at least 15milliseconds.
 */
void HTU21D::reset() {
    I2Cdev::writeByte(devAddr, HTU21D_RESET, 0);
    delay(15);
}

