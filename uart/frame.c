/*
 * frame.c: what the UART does to one byte, and the divisor for a baud
 * rate. Pure logic with no registers, so make test can check it on your
 * own computer.
 */
#include "board.h"
#include "frame.h"

/* TODO (step 1): build the 10-bit frame of byte with shifts and ORs: the
 * start bit 0 in bit 0, byte's bits 0-7 in bits 1-8, the stop bit 1 in
 * bit 9 (see frame.h). */
uint16_t frame_bits(uint8_t byte) {
  (void)byte;
  return 0;
}

/* TODO (step 2): return the divisor that gives baud: UART_CLOCK_HZ
 * divided by (16 x baud). */
uint16_t divisor_for(uint32_t baud) {
  (void)baud;
  return 0;
}
