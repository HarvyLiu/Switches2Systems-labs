/*
 * uart.c: a polled driver for the board's UART. Each function waits by
 * reading UART_LSR until the bit it needs is set. It is in a file of its
 * own so that make asm can show what gcc made of it.
 */
#include "board.h"
#include "uart.h"

/* TODO (step 3): set LCR_DLAB, store the divisor's low byte in UART_DLL
 * and its high byte in UART_DLM, then set UART_LCR to LCR_8N1 (which also
 * turns DLAB off, so offset 0 is RBR and THR again). */
void uart_init(uint16_t divisor) {
  (void)divisor;
}

/* TODO (step 4): wait until LSR_THRE is set in UART_LSR, then store c in
 * UART_THR. */
void uart_putc(char c) {
  (void)c;
}

/* Given: one uart_putc() per character. */
void uart_puts(const char *s) {
  while (*s != '\0') uart_putc(*s++);
}

/* TODO (step 5): keep reading UART_LSR until LSR_DR is set, keeping the
 * reading that showed it. Then read UART_RBR (that clears LSR_DR), and
 * return UART_FRAMING_ERROR if that LSR reading had LSR_FE set, or else
 * the byte. Reading UART_LSR clears LSR_FE, so test the reading you kept. */
int uart_getc(void) {
  return 0;
}
