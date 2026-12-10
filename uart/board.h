/*
 * board.h: the registers of the course's simulated board (Part 29) that
 * this lab uses: the board timer and the UART (the serial port).
 *
 * The addresses are the course's own design. The UART keeps a subset of
 * the 16550's registers, at the 16550's offsets and with its names (TI
 * TL16C550D datasheet). Each register is a C name for one access to one
 * address: UART_THR = 'A' stores a byte to 0xFFFF2000, and UART_LSR loads
 * one. volatile tells the compiler that every access matters, so it must
 * not merge, remove or reorder them. The UART registers take single bytes
 * only (uint8_t): the board faults on any other size.
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

/* The board timer: a free-running 32-bit count of microseconds since reset,
 * one per instruction (course design). A program may read it but not set
 * it: a store to MTIME_LO faults on the board. */
#define MTIME_LO    (*(volatile uint32_t *)0xFFFF0010u)

/* ---- UART: a 16550 subset with no FIFOs (single bytes) ------------------- */

/* Offsets 0 and 1 are two registers each: which one you reach depends on
 * LCR_DLAB, bit 7 of UART_LCR. Offset 1 with DLAB = 0 is a register this
 * lab does not use. */
#define UART_RBR (*(volatile uint8_t *)0xFFFF2000u)  /* R: receiver buffer (LCR_DLAB = 0) */
#define UART_THR (*(volatile uint8_t *)0xFFFF2000u)  /* W: transmitter holding (LCR_DLAB = 0) */
#define UART_DLL (*(volatile uint8_t *)0xFFFF2000u)  /* R/W: divisor, low byte (LCR_DLAB = 1) */
#define UART_DLM (*(volatile uint8_t *)0xFFFF2001u)  /* R/W: divisor, high byte (LCR_DLAB = 1) */
#define UART_LCR (*(volatile uint8_t *)0xFFFF2003u)  /* R/W: line control */
#define UART_LSR (*(volatile uint8_t *)0xFFFF2005u)  /* R: line status */

/* The UART's clock: baud = UART_CLOCK_HZ / (16 x divisor). The divisor
 * starts at 0, which means 65536, so set it before sending. */
#define UART_CLOCK_HZ 1843200u

/* LSR bits */
#define LSR_DR   0x01u   /* data ready: a byte is waiting in RBR */
#define LSR_OE   0x02u   /* overrun: a byte arrived before RBR was read */
#define LSR_PE   0x04u   /* parity error */
#define LSR_FE   0x08u   /* framing error: the stop bit was 0 */
#define LSR_THRE 0x20u   /* THR is empty: you may store the next byte */
#define LSR_TEMT 0x40u   /* THR and the shift register are both empty */

/* LCR values */
#define LCR_DLAB 0x80u   /* divisor latch access: offsets 0 and 1 are DLL and DLM */
#define LCR_8N1  0x03u   /* 8 data bits, no parity, 1 stop bit */

#endif
