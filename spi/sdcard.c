/* sdcard.c: main. The ESP32-C3 starts a microSD card in SPI mode and reads
 * its first block, printing every step on UART0:
 *   80 clocks with CS high, then with CS low: CMD0 (go to the idle state,
 *   in SPI mode), CMD8 (the voltage check), CMD58 (read the OCR),
 *   CMD55 + CMD41 (ACMD41: start up) until R1 is 0, CMD58 again (is the
 *   card block addressed?), CMD17 (read block 0: wait for the start token
 *   0xfe, then 512 bytes and 2 CRC bytes).
 * The order of the commands follows Figure 7-2 (SPI Mode Initialization
 * Flow) of the SD Physical Layer Simplified Specification v2.00; the
 * timeouts and the number of tries are the course's choice.
 */
#include <stdint.h>
#include "wdt.h"
#include "uart0.h"
#include "systimer.h"
#include "spi2.h"
#include "sd.h"

static void put_hex8(uint32_t v) {
  put_char("0123456789abcdef"[(v >> 4) & 15u]);
  put_char("0123456789abcdef"[v & 15u]);
}

static void put_bytes(const uint8_t *b, int n) {
  for (int i = 0; i < n; i++) {
    put_char(' ');
    put_hex8(b[i]);
  }
}

/* One command in one 16-byte transaction: the 6-byte frame, then ten 0xff
 * bytes while the card answers. rx gets all 16 bytes that came back.
 * Returns the index of R1 in rx, or -1. */
static int command(uint8_t index, uint32_t arg, uint8_t rx[16], int show) {
  uint8_t tx[16];
  sd_cmd(tx, index, arg);
  for (int i = 6; i < 16; i++) tx[i] = 0xff;
  if (spi2_xfer(tx, rx, 16) != SPI2_OK) {
    put_str("  spi2_xfer failed\n");
    return -1;
  }
  int r = sd_find_r1(rx, 16, 6);
  if (show) {
    put_str("CMD");
    put_dec(index);
    put_str(" sent");
    put_bytes(tx, 6);
    put_str("\n  got");
    put_bytes(rx, 16);
    put_str("\n");
  }
  return r;
}

int main(void) {
  watchdogs_off();
  systimer_init();
  put_str("\n== spi: a microSD card in SPI mode, chip select by hand ==\n");
  spi2_init();
  put_str("GP-SPI2: 400 kHz, mode 0; SCK GPIO6, MOSI GPIO7, MISO GPIO2, CS GPIO10\n");

  uint8_t ff[64], rx[64];
  for (int i = 0; i < 64; i++) ff[i] = 0xff;

  /* At least 74 clocks with CS high before the first command: 10 bytes of
   * 0xff are 80 clocks. */
  spi2_xfer(ff, rx, 10);
  put_str("80 clocks with CS high\n");

  cs_select();
  int r = command(0, 0, rx, 1);
  if (r < 0) { put_str("no R1 after CMD0: stop\n"); for (;;) { } }
  put_str("  R1 = ");
  put_hex8(rx[r]);
  put_str(" at byte ");
  put_dec((uint32_t)r);
  put_str("\n");

  r = command(8, 0x1AA, rx, 1);
  if (r < 0 || r + 5 > 16) { put_str("no R7 after CMD8: stop\n"); for (;;) { } }
  put_str("  R7 =");
  put_bytes(&rx[r], 5);
  put_str("\n");

  r = command(58, 0, rx, 1);
  if (r >= 0 && r + 5 <= 16) {
    put_str("  R1 = ");
    put_hex8(rx[r]);
    put_str(", OCR =");
    put_bytes(&rx[r + 1], 4);
    put_str("\n");
  }

  uint32_t tries = 0, r1 = 0xff;
  do {
    command(55, 0, rx, 0);                       /* CMD55: the next command is an application command */
    r = command(41, 0x40000000u, rx, 0);         /* ACMD41 with HCS (bit 30) = 1 */
    r1 = r < 0 ? 0xffu : rx[r];
    tries++;
  } while (r1 == 0x01 && tries < 200);
  put_str("ACMD41 (CMD55 then CMD41, arg 0x40000000): ");
  put_dec(tries);
  put_str(tries == 1 ? " try" : " tries");
  put_str(", last R1 = ");
  put_hex8(r1);
  put_str("\n");

  r = command(58, 0, rx, 1);
  if (r >= 0 && r + 5 <= 16) {
    uint32_t ocr = ((uint32_t)rx[r + 1] << 24) | ((uint32_t)rx[r + 2] << 16) |
                   ((uint32_t)rx[r + 3] << 8) | rx[r + 4];
    put_str("  OCR = ");
    put_hex(ocr);
    put_str(", CCS (bit 30) = ");
    put_dec((ocr >> 30) & 1u);
    put_str("\n");
  }

  /* A block is 512 bytes and a transaction at most 64, so CS has to stay
   * low across many transactions: that is why this lab drives CS by hand. */
  cs_deselect();
  spi2_xfer(ff, rx, 1);
  cs_select();
  uint8_t tx[8];
  sd_cmd(tx, 17, 0);                             /* CMD17: read block 0 */
  tx[6] = 0xff;
  tx[7] = 0xff;
  spi2_xfer(tx, rx, 8);
  put_str("CMD17 sent");
  put_bytes(tx, 6);
  put_str("\n  got");
  put_bytes(rx, 8);
  put_str("\n");

  static uint8_t block[514];                     /* 512 data bytes and 2 CRC bytes */
  int got = 0, token = 0;
  uint32_t waited = 0;
  for (int k = 0; k < 40 && !token; k++) {       /* look for the start token 0xfe, 64 bytes at a time */
    spi2_xfer(ff, rx, 64);
    for (int i = 0; i < 64; i++) {
      if (!token) {
        if (rx[i] == 0xfe) token = 1;
        else waited++;
      } else {
        block[got++] = rx[i];
      }
    }
  }
  while (token && got < 514) {
    int n = 514 - got > 64 ? 64 : 514 - got;
    spi2_xfer(ff, rx, n);
    for (int i = 0; i < n; i++) block[got++] = rx[i];
  }
  cs_deselect();
  if (!token) {
    put_str("no start token: stop\n");
    for (;;) { }
  }
  put_str("start token fe after ");
  put_dec(waited);
  put_str(" more bytes\n");
  put_str("block 0 bytes 0-15:");
  put_bytes(block, 16);
  put_str("\nblock 0 bytes 510-511:");
  put_bytes(&block[510], 2);
  put_str("\ndone\n");
  for (;;) { }
}
