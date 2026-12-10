/* spibits.c: bytes into GP-SPI2's 32-bit buffers and back (spibits.h). */
#include "spibits.h"

int spi_pack(const uint8_t *tx, int n, uint32_t w[16]) {
  /* TODO (checkpoint 1): if n is not 1 to 64, return 0. Otherwise set the
   * (n + 3) / 4 words you need to 0, put byte i into w[i / 4], shifted
   * left (as a uint32_t) by 8 * (i % 4), and return the number of words. */
  (void)tx;
  (void)n;
  (void)w;
  return 0;
}

void spi_unpack(const uint32_t w[16], int n, uint8_t *rx) {
  /* TODO (checkpoint 1): if n is 1 to 64, rx[i] = byte i of the words:
   * w[i / 4] shifted right by 8 * (i % 4), low 8 bits. */
  (void)w;
  (void)n;
  (void)rx;
}
