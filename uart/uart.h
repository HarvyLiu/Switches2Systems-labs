/* uart.h: a polled driver for the board's UART (uart.c), 8N1. */
#ifndef UART_H
#define UART_H

#include <stdint.h>

/* What uart_getc() returns for a byte that arrived with a framing error. */
#define UART_FRAMING_ERROR (-1)

/* Set the divisor latch to divisor, then the line to 8N1 with DLAB off. */
void uart_init(uint16_t divisor);

/* Wait until THR is empty (LSR_THRE), then store c in THR. */
void uart_putc(char c);

/* Send every character of the string s, up to its 0. */
void uart_puts(const char *s);

/* Wait until a byte is ready (LSR_DR), then read it from RBR. Returns the
 * byte (0-255), or UART_FRAMING_ERROR if the same LSR reading that showed
 * LSR_DR also showed LSR_FE. */
int uart_getc(void);

#endif
