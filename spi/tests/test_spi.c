/*
 * tests/test_spi.c: tests spibits.c and sd.c on your own computer (not on
 * the chip), built with the sanitizers. make test runs it.
 *
 * Where the expected numbers come from:
 *   - crc7: the three examples in the SD Physical Layer Simplified
 *     Specification v2.00, section 4.5 (CMD0, CMD17, and CMD17's response);
 *   - sd_cmd: CMD0's whole frame, 40 00 00 00 00 95, is printed in the
 *     same spec's SPI chapter; the other frames are what its rules give
 *     (computed with the course's crc7);
 *   - sd_find_r1: the bytes Wokwi's microSD card sent back to CMD0 and CMD8
 *     in the course's research run (docs/m11-research/runs/part30b-sd-gpio.json).
 *
 * One line per function: PASS, or FAIL with the first case that went
 * wrong. The exit status is the number of FAILs.
 */
#include <stdio.h>
#include <string.h>
#include "../spibits.h"
#include "../sd.h"

static int failed;

static void report(const char *topic, const char *fail, const char *pass) {
  if (fail[0]) {
    printf("FAIL  %s: %s\n", topic, fail);
    failed++;
  } else {
    printf("PASS  %s: %s\n", topic, pass);
  }
}

static void hexbytes(char *out, size_t size, const uint8_t *b, int n) {
  size_t k = 0;
  out[0] = 0;
  for (int i = 0; i < n && k + 4 < size; i++) k += (size_t)snprintf(out + k, size - k, i ? " %02x" : "%02x", b[i]);
}

/* ------------------------------------------------ checkpoint 1: spibits.c */

#define HINT1 "(checkpoint 1: byte i goes in w[i / 4], shifted left by 8 * (i %% 4))"

static void test_pack(void) {
  char fail[400] = "";
  uint32_t w[16];

  /* CMD0's frame: 6 bytes, two words */
  const uint8_t cmd0[6] = { 0x40, 0x00, 0x00, 0x00, 0x00, 0x95 };
  memset(w, 0, sizeof w);
  int k = spi_pack(cmd0, 6, w);
  if (w[0] != 0x00000040u || w[1] != 0x00009500u) {
    snprintf(fail, sizeof fail, "bytes 40 00 00 00 00 95 gave W0 0x%08x, W1 0x%08x; want 0x00000040, 0x00009500 " HINT1,
             (unsigned)w[0], (unsigned)w[1]);
  } else if (k != 2) {
    snprintf(fail, sizeof fail, "6 bytes returned %d words, want 2 (checkpoint 1: (n + 3) / 4 words)", k);
  }

  /* four bytes, one word */
  const uint8_t four[4] = { 0xa5, 0x3c, 0x48, 0x69 };
  if (!fail[0]) {
    memset(w, 0, sizeof w);
    k = spi_pack(four, 4, w);
    if (k != 1 || w[0] != 0x69483ca5u)
      snprintf(fail, sizeof fail, "bytes a5 3c 48 69 gave %d word(s), W0 0x%08x; want 1, 0x69483ca5 " HINT1, k, (unsigned)w[0]);
  }

  /* a byte of 0x80 or more at the top of a word: shifted as an int, it
   * would not fit (undefined behavior, which the sanitizer stops) */
  const uint8_t high[4] = { 0xde, 0xad, 0xbe, 0xef };
  if (!fail[0]) {
    memset(w, 0, sizeof w);
    k = spi_pack(high, 4, w);
    if (k != 1 || w[0] != 0xefbeaddeu)
      snprintf(fail, sizeof fail, "bytes de ad be ef gave %d word(s), W0 0x%08x; want 1, 0xefbeadde (checkpoint 1: shift a uint32_t, not an int)", k, (unsigned)w[0]);
  }

  /* the words are set, not ORed into what was there; the word after the
   * last one is not touched */
  const uint8_t five[5] = { 0x01, 0x02, 0x03, 0x04, 0x05 };
  if (!fail[0]) {
    for (int i = 0; i < 16; i++) w[i] = 0xdeadbeefu;
    k = spi_pack(five, 5, w);
    if (k != 2 || w[0] != 0x04030201u || w[1] != 0x00000005u || w[2] != 0xdeadbeefu)
      snprintf(fail, sizeof fail,
               "bytes 01 02 03 04 05 into words that held 0xdeadbeef gave %d word(s), W0 0x%08x, W1 0x%08x, W2 0x%08x; "
               "want 2, 0x04030201, 0x00000005, W2 untouched 0xdeadbeef (checkpoint 1: set the words you need to 0 first, and only those)",
               k, (unsigned)w[0], (unsigned)w[1], (unsigned)w[2]);
  }

  /* all 64 bytes */
  uint8_t all[64];
  for (int i = 0; i < 64; i++) all[i] = (uint8_t)i;
  if (!fail[0]) {
    memset(w, 0, sizeof w);
    k = spi_pack(all, 64, w);
    if (k != 16 || w[0] != 0x03020100u || w[15] != 0x3f3e3d3cu)
      snprintf(fail, sizeof fail, "bytes 00 01 ... 3f (64) gave %d words, W0 0x%08x, W15 0x%08x; want 16, 0x03020100, 0x3f3e3d3c " HINT1,
               k, (unsigned)w[0], (unsigned)w[15]);
  }

  /* n out of range */
  if (!fail[0]) {
    for (int i = 0; i < 16; i++) w[i] = 0xdeadbeefu;
    int k0 = spi_pack(all, 0, w);
    int k65 = spi_pack(all, 65, w);
    if (k0 != 0 || k65 != 0 || w[0] != 0xdeadbeefu)
      snprintf(fail, sizeof fail, "n = 0 returned %d and n = 65 returned %d, W0 0x%08x; want 0, 0 and nothing written (checkpoint 1: one transaction is 1 to 64 bytes)",
               k0, k65, (unsigned)w[0]);
  }
  report("spi_pack", fail, "byte 0 in W0 bits 7:0; 40 00 00 00 00 95 is 0x00000040 0x00009500; de ad be ef is 0xefbeadde; 1 to 64 bytes");
}

static void test_unpack(void) {
  char fail[400] = "", got[200];
  uint8_t rx[8];

  const uint32_t w1[16] = { 0x69483ca5u };
  memset(rx, 0x77, sizeof rx);
  spi_unpack(w1, 4, rx);
  hexbytes(got, sizeof got, rx, 4);
  if (memcmp(rx, "\xa5\x3c\x48\x69", 4) != 0)
    snprintf(fail, sizeof fail, "W0 0x69483ca5 gave %s, want a5 3c 48 69 (checkpoint 1: byte i is w[i / 4] shifted right by 8 * (i %% 4))", got);

  /* five bytes: rx[5] must stay as it was */
  const uint32_t w2[16] = { 0x04030201u, 0xffffff05u };
  if (!fail[0]) {
    memset(rx, 0x77, sizeof rx);
    spi_unpack(w2, 5, rx);
    hexbytes(got, sizeof got, rx, 6);
    if (memcmp(rx, "\x01\x02\x03\x04\x05\x77", 6) != 0)
      snprintf(fail, sizeof fail, "W0 0x04030201, W1 0xffffff05, n = 5 gave %s, want 01 02 03 04 05 and rx[5] untouched 77 (checkpoint 1: n bytes, no more)", got);
  }

  if (!fail[0]) {
    memset(rx, 0x77, sizeof rx);
    spi_unpack(w2, 0, rx);
    spi_unpack(w2, 65, rx);
    if (rx[0] != 0x77)
      snprintf(fail, sizeof fail, "n = 0 or n = 65 wrote rx[0] = 0x%02x; want nothing written (checkpoint 1: 1 to 64 bytes)", rx[0]);
  }
  report("spi_unpack", fail, "W0 0x69483ca5 is a5 3c 48 69; exactly n bytes");
}

/* ------------------------------------------------ checkpoint 2: crc7 */

static void test_crc7(void) {
  char fail[300] = "";
  static const struct { uint8_t b[5]; uint8_t want; const char *what; } cases[] = {
    { { 0x40, 0x00, 0x00, 0x00, 0x00 }, 0x4a, "the spec's CMD0 example, 1001010" },
    { { 0x51, 0x00, 0x00, 0x00, 0x00 }, 0x2a, "the spec's CMD17 example, 0101010" },
    { { 0x11, 0x00, 0x00, 0x09, 0x00 }, 0x33, "the spec's example response to CMD17, 0110011" },
    { { 0x48, 0x00, 0x00, 0x01, 0xaa }, 0x43, "CMD8 with argument 0x1AA: 0x87 >> 1" },
  };
  for (unsigned i = 0; i < sizeof cases / sizeof cases[0] && !fail[0]; i++) {
    uint8_t got = crc7(cases[i].b, 5);
    if (got != cases[i].want) {
      char in[40];
      hexbytes(in, sizeof in, cases[i].b, 5);
      snprintf(fail, sizeof fail, "crc7(%s) gave 0x%02x, want 0x%02x (checkpoint 2: %s)", in, got, cases[i].want, cases[i].what);
    }
  }
  if (!fail[0]) {
    const uint8_t one = 0x80;
    uint8_t got = crc7(&one, 1);
    if (got != 0x41)
      snprintf(fail, sizeof fail, "crc7(80), one byte, gave 0x%02x, want 0x41 (checkpoint 2: use n, the number of bytes)", got);
  }
  report("crc7", fail, "the spec's three examples: CMD0 0x4a, CMD17 0x2a, CMD17's response 0x33; CMD8 0x43");
}

/* ------------------------------------------------ checkpoint 3: sd_cmd */

static void test_sd_cmd(void) {
  char fail[300] = "";
  static const struct { uint8_t index; uint32_t arg; uint8_t want[6]; } cases[] = {
    { 0, 0x00000000u, { 0x40, 0x00, 0x00, 0x00, 0x00, 0x95 } },
    { 8, 0x000001aau, { 0x48, 0x00, 0x00, 0x01, 0xaa, 0x87 } },
    { 55, 0x00000000u, { 0x77, 0x00, 0x00, 0x00, 0x00, 0x65 } },
    { 41, 0x40000000u, { 0x69, 0x40, 0x00, 0x00, 0x00, 0x77 } },
    { 58, 0x00000000u, { 0x7a, 0x00, 0x00, 0x00, 0x00, 0xfd } },
    { 17, 0x00000000u, { 0x51, 0x00, 0x00, 0x00, 0x00, 0x55 } },
  };
  for (unsigned i = 0; i < sizeof cases / sizeof cases[0] && !fail[0]; i++) {
    uint8_t out[6];
    memset(out, 0x77, sizeof out);
    sd_cmd(out, cases[i].index, cases[i].arg);
    if (memcmp(out, cases[i].want, 6) != 0) {
      char got[40], want[40];
      hexbytes(got, sizeof got, out, 6);
      hexbytes(want, sizeof want, cases[i].want, 6);
      snprintf(fail, sizeof fail, "sd_cmd(CMD%u, arg 0x%08x) gave %s, want %s "
               "(checkpoint 3: 01 and the index, the argument most significant byte first, then crc7 << 1 | 1)",
               cases[i].index, (unsigned)cases[i].arg, got, want);
    }
  }
  report("sd_cmd", fail, "CMD0 40 00 00 00 00 95, CMD8 48 00 00 01 aa 87, CMD55, ACMD41, CMD58, CMD17");
}

/* ------------------------------------------------ checkpoint 4: sd_find_r1 */

static void test_find_r1(void) {
  char fail[300] = "";
  /* recorded on Wokwi: what came back while CMD0 and CMD8 (6 bytes each,
   * then ten 0xff) went out */
  const uint8_t rx0[16] = { 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x01, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
  const uint8_t rx8[16] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x01, 0x00, 0x00, 0x01, 0xaa, 0xff, 0xff, 0xff, 0xff };
  uint8_t none[16], last[16], high[16];
  memset(none, 0xff, sizeof none);
  memset(last, 0xff, sizeof last);
  last[15] = 0x01;
  memset(high, 0xff, sizeof high);
  high[7] = 0xc1;                              /* bit 7 set: not R1, even though it is not 0xff */
  high[8] = 0x05;

  static const char *const what[] = {
    "Wokwi's reply to CMD0, from byte 6",
    "Wokwi's reply to CMD0, from byte 0 (the 00 that came in during the command)",
    "Wokwi's reply to CMD8, from byte 6",
    "sixteen bytes of ff",
    "R1 in the last byte",
    "c1 at byte 7 has bit 7 set; 05 at byte 8 is R1",
    "from = 16: nothing left to search",
  };
  const uint8_t *bufs[] = { rx0, rx0, rx8, none, last, high, rx0 };
  const int from[] = { 6, 0, 6, 6, 6, 6, 16 };
  const int want[] = { 7, 0, 7, -1, 15, 8, -1 };
  for (unsigned i = 0; i < sizeof want / sizeof want[0] && !fail[0]; i++) {
    int got = sd_find_r1(bufs[i], 16, from[i]);
    if (got != want[i])
      snprintf(fail, sizeof fail, "%s gave %d, want %d (checkpoint 4: the first byte at or after `from` with bit 7 clear, else -1)",
               what[i], got, want[i]);
  }
  report("sd_find_r1", fail, "Wokwi's CMD0 reply: R1 0x01 at byte 7 (byte 0 if you search from 0); -1 when there is none");
}

int main(void) {
  test_pack();
  test_unpack();
  test_crc7();
  test_sd_cmd();
  test_find_r1();
  return failed;
}
