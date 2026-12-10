/* sd.c: the SD card's command frame, its CRC7, and finding the reply
 * (sd.h says what each function does). */
#include "sd.h"

uint8_t crc7(const uint8_t *buf, int n) {
  /* TODO (checkpoint 2): the 7-bit CRC of buf[0..n-1], most significant
   * bit first. Keep the remainder in bits 6:0 of a variable that starts
   * at 0. For each bit: note the remainder's top bit (bit 6), shift the
   * remainder left by one and keep 7 bits, and if the data bit XOR that
   * top bit is 1, XOR in 0x09 (x^3 + 1; the x^7 term is the bit that
   * just left the top). */
  (void)buf;
  (void)n;
  return 0;
}

void sd_cmd(uint8_t out[6], uint8_t index, uint32_t arg) {
  /* TODO (checkpoint 3): out[0] is 01 and then the 6-bit index; out[1]
   * to out[4] are the argument, most significant byte first; out[5] is
   * crc7() of out[0..4] in bits 7:1, and the end bit 1 in bit 0. */
  (void)index;
  (void)arg;
  for (int i = 0; i < 6; i++) out[i] = 0;
}

int sd_find_r1(const uint8_t *rx, int n, int from) {
  /* TODO (checkpoint 4): the index of the first byte at or after `from`
   * whose bit 7 is 0, or -1 if no byte up to rx[n - 1] has bit 7 clear. */
  (void)rx;
  (void)n;
  (void)from;
  return -1;
}
