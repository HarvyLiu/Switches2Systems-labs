/* frame.h: one byte as a serial frame, and the divisor for a baud rate
 * (frame.c). Pure logic: no registers, so make test checks it on your own
 * computer. */
#ifndef FRAME_H
#define FRAME_H

#include <stdint.h>

/* The 10 bits of the 8N1 frame that carries byte, in the order they go
 * down the wire: bit 0 of the result is the first bit sent, bit 9 the last.
 *   bit 0       the start bit, 0
 *   bits 1-8    the data bits, least significant first: bit 1 is byte's bit 0
 *   bit 9       the stop bit, 1
 * frame_bits('E') is 0x28A: 0101000101 when written first bit first. */
uint16_t frame_bits(uint8_t byte);

/* The divisor latch value (DLL and DLM) for a baud rate:
 * UART_CLOCK_HZ / (16 x baud). divisor_for(115200) is 1. */
uint16_t divisor_for(uint32_t baud);

#endif
