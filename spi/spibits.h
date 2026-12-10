/* spibits.h: the bytes of one GP-SPI2 transaction in its 32-bit data
 * buffers W0-W15, the pure part (spibits.c): no registers, so
 * tests/test_spi.c can run it on your own computer.
 *
 * The ESP32-C3 TRM v1.4, chapter 27: in a CPU-controlled transfer the
 * controller sends 1 to 64 bytes from W0-W15 and puts the bytes it
 * receives back into W0-W15; byte 0 is W0 bits 7:0, byte 1 is W0 bits
 * 15:8, ..., byte 4 is W1 bits 7:0. */
#ifndef SPIBITS_H
#define SPIBITS_H

#include <stdint.h>

#define SPI_MAX_BYTES 64

/* Puts tx[0..n-1] into w[0], w[1], ...: byte i goes to w[i / 4], bits
 * 8 * (i % 4) + 7 down to 8 * (i % 4). Writes only the (n + 3) / 4 words
 * it needs, with the unused bytes of the last one 0, and returns that
 * number of words. If n is not 1 to 64, writes nothing and returns 0. */
int spi_pack(const uint8_t *tx, int n, uint32_t w[16]);

/* The reverse: rx[i] is byte i of w[0], w[1], ..., for i from 0 to n - 1.
 * If n is not 1 to 64, writes nothing. */
void spi_unpack(const uint32_t w[16], int n, uint8_t *rx);

#endif
