#ifndef FCW_CRC8_H
#define FCW_CRC8_H

#include <stddef.h>
#include <stdint.h>

/* Calculate CRC-8 with polynomial 0x07 and initial value 0x00. */
/* The caller must provide a valid buffer when length is nonzero. */
uint8_t crc8_calculate(const uint8_t *data, size_t length);

#endif
