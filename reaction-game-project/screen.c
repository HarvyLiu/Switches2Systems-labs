/*
 * screen.c: the SSD1306 (Solomon Systech datasheet Rev 1.1) over I2C0.
 *
 * After the address, each transaction's first byte is a control byte:
 * 0x00 says the bytes that follow are commands, 0x40 that they are display
 * data (datasheet 8.1.5.1). The whole picture is 1024 bytes and the
 * controller's TX RAM holds 32, so it goes out 16 bytes at a time: 64
 * transactions (and one for the window), about 120 ms at 100 kHz.
 */
#include "c3.h"
#include "uart0.h"
#include "i2c0.h"
#include "frame.h"
#include "screen.h"

static uint8_t fb[FRAME_BYTES];   /* the picture: 1024 bytes in .bss */
static int present;               /* 1 if the display ACKed its setup */

void screen_init(void) {
  /* AEh display off; 20h 00h horizontal addressing; A1h column address
   * 127 to SEG0 and C8h COM scan remapped (the course's research run, with
   * neither, came out mirrored left to right); 8Dh 14h the charge pump on,
   * then AFh display on, in the order the datasheet's charge pump note
   * gives (datasheet 10.1.3, 10.1.8, 10.1.12, 10.1.14 and the charge
   * pump note at its end). */
  static const uint8_t setup[] = {0xAE, 0x20, 0x00, 0xA1, 0xC8, 0x8D, 0x14, 0xAF};
  i2c0_init();
  present = i2c0_write(OLED_ADDR, 0x00, setup, sizeof setup) == I2C0_OK;
  put_str(present ? "screen: SSD1306 at 0x3c ACKed its setup\n"
                  : "screen: no ACK from 0x3c, no display\n");
}

void screen_show(const struct game *g, uint32_t ev) {
  static const uint8_t window[] = {0x21, 0, 127, 0x22, 0, 7};   /* columns 0-127, pages 0-7 */
  if (!present) return;
  frame_scores(fb, g, ev);
  uint32_t nacks = 0;
  if (i2c0_write(OLED_ADDR, 0x00, window, sizeof window) != I2C0_OK) nacks++;
  for (uint32_t k = 0; k < FRAME_BYTES; k += 16)
    if (i2c0_write(OLED_ADDR, 0x40, &fb[k], 16) != I2C0_OK) nacks++;
  put_str("screen: round ");
  put_dec(g->round);
  put_str(" drawn, NACKs ");
  put_dec(nacks);
  put_str("\n");
}
