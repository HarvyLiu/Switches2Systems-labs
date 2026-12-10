/* sd.h: talking to an SD card in SPI mode, the pure part (sd.c): no
 * registers, so tests/test_spi.c can run it on your own computer.
 *
 * Source: the SD Physical Layer Simplified Specification v2.00 (SD
 * Association, 2006), section 7 (SPI mode): a command is 6 bytes, and its
 * last byte carries a CRC7 of the first five. */
#ifndef SD_H
#define SD_H

#include <stdint.h>

/* The 7-bit CRC of the first n bytes of buf, with the generator
 * polynomial x^7 + x^3 + 1, the most significant bit of buf[0] first.
 * The result is in bits 6:0. */
uint8_t crc7(const uint8_t *buf, int n);

/* The 6-byte command frame for command `index` (0-63) with a 32-bit
 * argument: 0 1 index[5:0], argument bits 31:24, 23:16, 15:8, 7:0,
 * then CRC7 (of those five bytes) and an end bit 1. */
void sd_cmd(uint8_t out[6], uint8_t index, uint32_t arg);

/* The card's reply starts with R1, a byte whose bit 7 is 0. Returns the
 * index of the first byte at or after `from` (up to n - 1) with bit 7
 * clear, or -1 if there is none. Pass from = 6 to skip the bytes that came
 * in while the 6-byte command itself went out. */
int sd_find_r1(const uint8_t *rx, int n, int from);

#endif
