/* uart0.c: UART0 through its FIFO register (TRM v1.4 chapter 26).
 *
 * The ROM bootloader has already set UART0 up to print its own messages (at
 * 115200 baud), so there is nothing to configure: a byte written to
 * UART0_FIFO joins the transmit FIFO (128 bytes by default, TRM 26.4), and
 * UART0_STATUS says how full it is (TXFIFO_CNT) and how many received bytes
 * wait (RXFIFO_CNT).
 */
#include "c3.h"
#include "uart0.h"

#define TXFIFO_CNT(status) (((status) >> UART_TXFIFO_CNT_S) & UART_FIFO_CNT_V)
#define RXFIFO_CNT(status) ((status) & UART_FIFO_CNT_V)

void put_char(char c) {
  while (TXFIFO_CNT(UART0_STATUS) >= 126u) { }   /* nearly full (128): wait */
  UART0_FIFO = (uint8_t)c;
}

void put_str(const char *s) {
  while (*s) {
    if (*s == '\n') put_char('\r');
    put_char(*s++);
  }
}

void put_dec(uint32_t v) {
  char buf[11];
  int i = 10;
  buf[i] = '\0';
  do {
    buf[--i] = (char)('0' + v % 10u);
    v /= 10u;
  } while (v != 0);
  put_str(&buf[i]);
}

void put_hex(uint32_t v) {
  put_str("0x");
  for (int shift = 28; shift >= 0; shift -= 4) put_char("0123456789abcdef"[(v >> shift) & 0xFu]);
}

int get_char(void) {
  if (RXFIFO_CNT(UART0_STATUS) == 0) return -1;
  return (int)(UART0_FIFO & 0xFFu);
}
