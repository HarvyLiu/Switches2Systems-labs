/*
 * uart.h: the polled UART helpers from the uart chapter, given complete.
 *
 * uart_init sets the divisor first (it starts at 0, which means 65536),
 * then 8N1. uart_putc waits until THR is empty (LSR_THRE), then stores the
 * byte. Sending stays polled in this lab: only receiving uses the
 * interrupt.
 */
#ifndef UART_H
#define UART_H

#include "board.h"

static inline void uart_init(uint16_t divisor) {
  UART_LCR = LCR_DLAB;                 /* offsets 0 and 1 are the divisor */
  UART_DLL = (uint8_t)divisor;
  UART_DLM = (uint8_t)(divisor >> 8);
  UART_LCR = LCR_8N1;                  /* back to RBR/THR and IER; 8N1 */
}

static inline void uart_putc(char c) {
  while ((UART_LSR & LSR_THRE) == 0) {
  }
  UART_THR = (uint8_t)c;
}

static inline void uart_puts(const char *s) {
  while (*s)
    uart_putc(*s++);
}

#endif
