/*
 * board.h: the registers of the course's simulated board (Part 29) that
 * this lab uses: the board timer and the GPIO pins.
 *
 * The addresses and the registers are the course's own design. Each
 * register is a C name for one access to one address: GPIO_OUT = 1 stores
 * a word to 0xFFFF1004, and GPIO_IN loads one. volatile tells the compiler
 * that every access matters, so it must not merge, remove or reorder them.
 * The GPIO registers take whole words only (uint32_t): the board faults on
 * any other size.
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

/* The board timer: a free-running 32-bit count of microseconds since reset,
 * one per instruction (course design). It counts up, and after 0xFFFFFFFF
 * it wraps around to 0. A program may read it but not set it: a store to
 * MTIME_LO faults on the board. */
#define MTIME_LO    (*(volatile uint32_t *)0xFFFF0010u)

/* ---- GPIO: 16 pins, one bit per pin in every register (whole words) ------ */

#define GPIO_IN       (*(volatile uint32_t *)0xFFFF1000u)  /* R:    the level of every pin */
#define GPIO_OUT      (*(volatile uint32_t *)0xFFFF1004u)  /* R/W:  the output latch */
#define GPIO_DIR      (*(volatile uint32_t *)0xFFFF1008u)  /* R/W:  1 = output, 0 = input */
#define GPIO_PULLUP   (*(volatile uint32_t *)0xFFFF100Cu)  /* R/W:  1 = pull-up on */
#define GPIO_PULLDOWN (*(volatile uint32_t *)0xFFFF1010u)  /* R/W:  1 = pull-down on */
#define GPIO_SET      (*(volatile uint32_t *)0xFFFF1014u)  /* W:    OUT |= value */
#define GPIO_CLR      (*(volatile uint32_t *)0xFFFF1018u)  /* W:    OUT &= ~value */

/* The wiring (course design). */
#define LED(n)   (1u << (n))       /* LEDs 0-7 are on pins 0-7: lit while the pin outputs 1 */
#define LED_MASK 0xFFu             /* all eight LED pins */
#define BTN0_PIN 8                 /* switch to ground: needs the pull-up, reads 0 when pressed */
#define BTN1_PIN 9                 /* switch to 3.3 V: needs the pull-down, reads 1 when pressed */
#define BTN0     (1u << BTN0_PIN)
#define BTN1     (1u << BTN1_PIN)

#endif
