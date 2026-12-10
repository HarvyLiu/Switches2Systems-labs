/*
 * play.h: one pass of the game's main loop (play.c), with no registers of
 * its own: it calls the functions below, which board.c, uart0.c,
 * systimer.c and screen.c give on the chip, and tests/test_play.c gives
 * as stand-ins on your own computer.
 */
#ifndef PLAY_H
#define PLAY_H

#include <stdint.h>
#include "game.h"

/* What the interrupt handler leaves for the main loop. volatile: the
 * handler changes it between any two instructions of main's code. */
struct shared {
  volatile uint32_t ticks;     /* 10 ms ticks so far */
  volatile uint32_t press;     /* 1: a press waits for the main loop */
  volatile uint32_t began;     /* when that press began (ms, its first edge) */
  volatile uint32_t settled;   /* when the tick saw it settle (ms) */
};

struct play {
  struct game g;
  uint32_t ticks_seen;         /* s->ticks when play_step last ran the game's tick */
};

void play_init(struct play *p, uint32_t now);

/* One pass of the main loop: feed the watchdog, take a waiting press,
 * run the game, print what happened, set the LEDs, redraw the screen. */
void play_step(struct play *p, struct shared *s);

/* What play_step calls (board.h, uart0.h, systimer.h and screen.h declare them too). */
void irq_off(void);
void irq_on(void);
void wdt_feed(void);
uint32_t now_ms(void);
uint32_t now_us(void);
void leds_set(uint32_t leds);
void put_str(const char *s);
void put_dec(uint32_t v);
void screen_show(const struct game *g, uint32_t ev);

#endif
