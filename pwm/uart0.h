/* uart0.h: print on UART0, the serial port the ROM already set up (uart0.c). */
#ifndef UART0_H
#define UART0_H

#include <stdint.h>

void put_char(char c);           /* one byte; waits while the transmit FIFO is full */
void put_str(const char *s);     /* a string; each \n goes out as \r\n */
void put_dec(uint32_t v);        /* v in decimal: 0, 42, 4294967295 */
void put_hex(uint32_t v);        /* v as 0x and eight hex digits: 0x0000002a */
int get_char(void);              /* the next received byte, or -1 if none has arrived */

#endif
