/*
 * board.h: the game's pins, interrupts, clock and watchdog on the ESP32-C3
 * (board.c). Wiring (the course's design, diagram.json): the button from
 * GPIO1 to ground, with the internal pull-up; the red LED (WAIT) on GPIO3
 * and the green LED (GO) on GPIO8, each through 220 ohm to ground; the
 * SSD1306 on GPIO4 (SDA) and GPIO5 (SCL).
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

#define BTN_PIN      1
#define LED_WAIT_PIN 3
#define LED_GO_PIN   8

/* CPU interrupt IDs the interrupt matrix maps the three sources to (the
 * course's choice; any free IDs 1-31 would do). */
#define ID_GPIO 1        /* the button's edges */
#define ID_TICK 2        /* SYSTIMER alarm 0, every 10 ms */
#define ID_UART 3        /* UART0: a received byte waits */

#define WDT_TIMEOUT_MS 2000u   /* MWDT0 resets the chip 2000 ms after the last feed */

/* Pins, the 10 ms tick, the button's and UART0's interrupts, all through
 * the interrupt matrix. Interrupts stay off (mstatus.MIE = 0): call
 * irq_on() when the handler's data is ready. */
void board_init(void);

uint32_t now_ms(void);           /* milliseconds since reset; wraps after 2^32 ms */
uint32_t button_level(void);     /* GPIO1: 1 up, 0 pressed */
void leds_set(uint32_t leds);    /* LED_WAIT and LED_GO bits (game.h) */

void irq_off(void);              /* mstatus.MIE = 0 */
void irq_on(void);               /* mstatus.MIE = 1 */

void wdt_arm(uint32_t timeout_ms);   /* MWDT0: reset the chip timeout_ms after the last feed */
void wdt_feed(void);                 /* start MWDT0's count again from 0 */

#endif
