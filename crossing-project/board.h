/*
 * board.h: the registers of the course's simulated board (Part 29).
 *
 * The board is the course machine of Parts 16-19 with two more devices:
 * GPIO pins (LEDs and buttons) and a UART (a serial port). The addresses and
 * the GPIO registers are the course's own design. The UART keeps a subset of
 * the 16550's registers, at the 16550's offsets and with its names (TI
 * TL16C550D datasheet).
 *
 * Each register is a C name for one access to one address: GPIO_OUT = 1
 * stores a word to 0xFFFF1004, and GPIO_IN loads one. volatile tells the
 * compiler that every access matters, so it must not merge, remove or
 * reorder them. Use whole words (uint32_t) for GPIO and single bytes
 * (uint8_t) for the UART: the board faults on any other size.
 *
 * The browser simulator (src/sim/rv32/map.ts and board.ts) is the reference:
 * tests/board-images.test.ts checks that every number here agrees with it.
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

/* ---- The Part 17 and Part 19 devices ------------------------------------ */

#define CONSOLE_OUT (*(volatile char *)0xFFFF0000u)      /* store a byte: it is printed */
#define EXIT        (*(volatile uint32_t *)0xFFFF000Cu)  /* store a word: the machine stops */

/* The board timer: microseconds since reset, one per instruction (course
 * design). A program may read it but not set it: a store to MTIME faults on
 * the board. MTIMECMP is the Part 19 timer interrupt's compare value. */
#define MTIME_LO    (*(volatile uint32_t *)0xFFFF0010u)
#define MTIME_HI    (*(volatile uint32_t *)0xFFFF0014u)
#define MTIMECMP_LO (*(volatile uint32_t *)0xFFFF0018u)
#define MTIMECMP_HI (*(volatile uint32_t *)0xFFFF001Cu)

/* ---- GPIO: 16 pins, one bit per pin in every register (whole words) ------ */

#define GPIO_IN       (*(volatile uint32_t *)0xFFFF1000u)  /* R:    the level of every pin */
#define GPIO_OUT      (*(volatile uint32_t *)0xFFFF1004u)  /* R/W:  the output latch */
#define GPIO_DIR      (*(volatile uint32_t *)0xFFFF1008u)  /* R/W:  1 = output, 0 = input */
#define GPIO_PULLUP   (*(volatile uint32_t *)0xFFFF100Cu)  /* R/W:  1 = pull-up on */
#define GPIO_PULLDOWN (*(volatile uint32_t *)0xFFFF1010u)  /* R/W:  1 = pull-down on */
#define GPIO_SET      (*(volatile uint32_t *)0xFFFF1014u)  /* W:    OUT |= value */
#define GPIO_CLR      (*(volatile uint32_t *)0xFFFF1018u)  /* W:    OUT &= ~value */
#define GPIO_RISE     (*(volatile uint32_t *)0xFFFF1020u)  /* R/W:  1 = a rising edge sets FLAG */
#define GPIO_FALL     (*(volatile uint32_t *)0xFFFF1024u)  /* R/W:  1 = a falling edge sets FLAG */
#define GPIO_FLAG     (*(volatile uint32_t *)0xFFFF1028u)  /* R/W1C: edge flags; write 1s to clear */
#define GPIO_IE       (*(volatile uint32_t *)0xFFFF102Cu)  /* R/W:  FLAG & IE requests the interrupt */

/* The wiring (course design). */
#define LED(n)   (1u << (n))       /* LEDs 0-7 are on pins 0-7: lit while the pin outputs 1 */
#define LED_MASK 0xFFu             /* all eight LED pins */
#define BTN0_PIN 8                 /* switch to ground: needs the pull-up, reads 0 when pressed */
#define BTN1_PIN 9                 /* switch to 3.3 V: needs the pull-down, reads 1 when pressed */
#define BTN0     (1u << BTN0_PIN)
#define BTN1     (1u << BTN1_PIN)

/* ---- UART: a 16550 subset with no FIFOs (single bytes) ------------------- */

#define UART_RBR (*(volatile uint8_t *)0xFFFF2000u)  /* R: receiver buffer (LCR_DLAB = 0) */
#define UART_THR (*(volatile uint8_t *)0xFFFF2000u)  /* W: transmitter holding (LCR_DLAB = 0) */
#define UART_DLL (*(volatile uint8_t *)0xFFFF2000u)  /* R/W: divisor, low byte (LCR_DLAB = 1) */
#define UART_IER (*(volatile uint8_t *)0xFFFF2001u)  /* R/W: interrupt enable (LCR_DLAB = 0) */
#define UART_DLM (*(volatile uint8_t *)0xFFFF2001u)  /* R/W: divisor, high byte (LCR_DLAB = 1) */
#define UART_IIR (*(volatile uint8_t *)0xFFFF2002u)  /* R: interrupt identification */
#define UART_LCR (*(volatile uint8_t *)0xFFFF2003u)  /* R/W: line control */
#define UART_LSR (*(volatile uint8_t *)0xFFFF2005u)  /* R: line status */

/* The UART's clock: baud = UART_CLOCK_HZ / (16 x divisor). Divisor 1 gives
 * 115200 baud and 12 gives 9600. The divisor starts at 0, which means 65536,
 * so set it before sending. */
#define UART_CLOCK_HZ 1843200u

/* LSR bits */
#define LSR_DR   0x01u   /* data ready: a byte is waiting in RBR */
#define LSR_OE   0x02u   /* overrun: a byte arrived before RBR was read */
#define LSR_PE   0x04u   /* parity error */
#define LSR_FE   0x08u   /* framing error: the stop bit was 0 */
#define LSR_THRE 0x20u   /* THR is empty: you may store the next byte */
#define LSR_TEMT 0x40u   /* THR and the shift register are both empty */

/* IER bits */
#define IER_RDA  0x01u   /* received data available */
#define IER_THRE 0x02u   /* THR empty */
#define IER_RLS  0x04u   /* receiver line status (OE, PE, FE) */

/* IIR values: bit 0 is 0 while an interrupt is pending */
#define IIR_NONE 0x01u   /* nothing pending */
#define IIR_RLS  0x06u   /* receiver line status (highest priority) */
#define IIR_RDA  0x04u   /* received data available */
#define IIR_THRE 0x02u   /* THR empty (lowest priority) */

/* LCR values */
#define LCR_DLAB 0x80u   /* divisor latch access: offsets 0 and 1 are DLL and DLM */
#define LCR_8N1  0x03u   /* 8 data bits, no parity, 1 stop bit */

#endif
