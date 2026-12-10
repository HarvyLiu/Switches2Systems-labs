/*
 * tests/headers.c: board.h and the lab's own headers together in one file.
 * make test compiles it for the board with -Werror, so a typing mistake in
 * a header, or a name two of them both define, fails the build. It is
 * never run.
 */
#include "../board.h"
#include "../frame.h"
#include "../uart.h"

uint32_t every_name(void) {
  uint32_t sum = MTIME_LO + UART_RBR + UART_DLL + UART_DLM + UART_LCR + UART_LSR + UART_CLOCK_HZ;
  UART_THR = (uint8_t)(LSR_DR | LSR_OE | LSR_PE | LSR_FE | LSR_THRE | LSR_TEMT);
  UART_LCR = (uint8_t)(LCR_DLAB | LCR_8N1);
  sum += frame_bits((uint8_t)sum) + divisor_for(sum);
  uart_init((uint16_t)sum);
  uart_putc((char)sum);
  uart_puts("x");
  sum += (uint32_t)(uart_getc() + UART_FRAMING_ERROR);
  return sum;
}
