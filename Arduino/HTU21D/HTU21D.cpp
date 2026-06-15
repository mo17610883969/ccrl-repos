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
#include <math.h>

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

/** CRC-8 validation per HTU21D datasheet.
 * Polynomial: x^8 + x^5 + x^4 + 1 (0x131, represented as 0x31 in 8-bit).
 * Initial value: 0xFF.
 * @param data Array of 3 bytes: MSB, LSB, CRC.
 * @return True if CRC matches, false otherwise.
 */
bool HTU21D::checkCRC8(uint8_t data[3]) {
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < 2; i++) {
        crc ^= data[i];
        for (uint8_t bit = 8; bit > 0; --bit) {
            if (crc & 0x80)
                crc = (crc << 1) ^ 0x31;
            else
                crc = (crc << 1);
        }
    }
    return crc == data[2];
}

/** Reads 3 bytes (MSB, LSB, CRC) and returns the temperature.
 * Performs CRC-8 validation; returns NAN on failure.
 * @return The measured temperature in degrees Celsius, or NAN on error.
 */
float HTU21D::getTemperature() {
    if (I2Cdev::readBytes(devAddr, HTU21D_RA_TEMPERATURE, 3, buffer) != 3) {
        return NAN;
    }
    if (!checkCRC8(buffer)) {
        return NAN;
    }
    // Combine MSB and LSB, clear the status bits (bit0 & bit1),
    // then calculate temperature per the datasheet formula
    uint16_t raw = ((uint16_t)buffer[0] << 8) | buffer[1];
    return ((float)(raw & 0xFFFC)) * 175.72 / 65536.0 - 46.85;
}

/** Reads 3 bytes (MSB, LSB, CRC) and returns the humidity.
 * Performs CRC-8 validation; returns NAN on failure.
 * @return The measured relative humidity in %, or NAN on error.
 */
float HTU21D::getHumidity() {
    if (I2Cdev::readBytes(devAddr, HTU21D_RA_HUMIDITY, 3, buffer) != 3) {
        return NAN;
    }
    if (!checkCRC8(buffer)) {
        return NAN;
    }
    // Combine MSB and LSB, clear the status bits (bit0 & bit1),
    // then calculate humidity per the datasheet formula
    uint16_t raw = ((uint16_t)buffer[0] << 8) | buffer[1];
    return ((float)(raw & 0xFFFC)) * 125.0 / 65536.0 - 6.0;
}

/** Does a soft reset of the HTU21D
 * This operation takes at least 15milliseconds.
 */
void HTU21D::reset() {
    I2Cdev::writeByte(devAddr, HTU21D_RESET, 0);
    delay(15);
}

