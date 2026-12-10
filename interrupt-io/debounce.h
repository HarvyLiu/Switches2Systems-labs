/*
 * debounce.h: debounce BTN0 with its edge interrupts and the timer tick.
 *
 * A bouncing switch makes many edges for one press, and every edge is a
 * GPIO interrupt. So the edges do not count presses. Each one only says
 * "the pin moved just now". The timer tick decides, with the quiet time
 * rule of the buttons chapter (the course's own rule), now measured with
 * the board timer:
 *
 *   A tick accepts the pin's reading only when at least QUIET_US
 *   microseconds have passed since the last edge. Accepting a reading
 *   makes it the button's state; a press is counted when the state
 *   changes from released to pressed. A tick that comes sooner after an
 *   edge changes nothing.
 *
 * Every edge, the press's first one and every bounce, restarts the quiet
 * time. Measure "how long since the last edge" as now - last_edge, with
 * unsigned numbers, as elapsed() did in timers-fsm: it stays right when
 * the 32-bit timer wraps from 0xFFFFFFFF to 0.
 *
 * Pure logic, with no registers: the GPIO handler calls debounce_edge()
 * and the timer handler calls debounce_tick() with MTIME_LO and the
 * reading, and tests/test_debounce.c calls both on your own computer.
 */
#ifndef DEBOUNCE_H
#define DEBOUNCE_H

#include <stdint.h>

#define QUIET_US 10000u   /* 10 ms with no edge: the bounce is over */

struct debounce {
  uint32_t last_edge;     /* the board time of the latest edge */
  uint32_t pressed;       /* the accepted state: 1 = pressed, 0 = released */
};

/* Released, and the last edge at time 0. */
void debounce_init(struct debounce *d);

/* An edge on the button's pin at time now (us). */
void debounce_edge(struct debounce *d, uint32_t now);

/* A timer tick at time now (us); pressed is the pin's reading now (1 =
 * pressed). Returns 1 if this tick accepts a press, otherwise 0. */
uint32_t debounce_tick(struct debounce *d, uint32_t now, uint32_t pressed);

#endif
