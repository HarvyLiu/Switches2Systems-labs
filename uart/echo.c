/*
 * echo.c: main. It sets the UART to 115200 8N1, says "ready", then sends
 * back every byte the terminal sends: Enter ('\r') comes back as "\r\n"
 * (the start of a new line), and a byte that arrived with a framing error
 * comes back as '?'. It runs forever.
 */
#include "frame.h"
#include "uart.h"

int main(void) {
  uart_init(divisor_for(115200));
  uart_puts("ready\r\n");
  for (;;) {
    int c = uart_getc();
    if (c == UART_FRAMING_ERROR) {
      uart_putc('?');
    } else if (c == '\r') {
      uart_putc('\r');
      uart_putc('\n');
    } else {
      uart_putc((char)c);
    }
  }
}
