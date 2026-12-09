#include "crc8.h"

uint8_t crc8_calculate(const uint8_t *data, size_t length)
{
    uint8_t crc = 0u;

    /* Process every byte in the input buffer. */
    for (size_t index = 0u; index < length; ++index) {
        crc ^= data[index];

        /* Process all eight bits of the current byte. */
        for (uint8_t bit = 0u; bit < 8u; ++bit) {
            if ((crc & 0x80u) != 0u) {
                crc = (uint8_t)((crc << 1) ^ 0x07u);
            } else {
                crc = (uint8_t)(crc << 1);
            }
        }
    }

    return crc;
}