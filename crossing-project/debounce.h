/*
 * debounce.h: BTN0's edges and the timer tick in, accepted presses out.
 * Pure logic: no registers, so tests/test_debounce.c can test it on your
 * own computer. crossing.c calls debounce_edge() from the button's
 * interrupt, for every edge of BTN0, rising or falling, and
 * debounce_tick() from the timer's, every 10 ms.
 *
 * The rule (the course's own, checked only on the course's bounce model):
 * every edge restarts the quiet time. Once BTN0 has been quiet, with no
 * edge at all, for at least QUIET_US, its level is settled: if it settled
 * at a new level, and that level is 0 (pressed: the switch connects the
 * pin to ground), that is one press.
 */
#ifndef DEBOUNCE_H
#define DEBOUNCE_H

#include <stdint.h>

#define QUIET_US 20000u   /* 20 ms with no edge: the level has settled */

struct debounce {
  uint32_t last_edge;     /* the board time (us) of the last edge */
  uint32_t settled;       /* the last settled level: 1 up, 0 pressed */
};

/* Start with BTN0 settled at `level` (1: up), as if its last edge were
 * QUIET_US ago. now is the board time (MTIME_LO). */
void debounce_init(struct debounce *d, uint32_t now, uint32_t level);

/* An edge of BTN0 at board time now (us): it restarts the quiet time. */
void debounce_edge(struct debounce *d, uint32_t now);

/* A tick at board time now (us), with BTN0's level now (0 or 1).
 * Returns 1 if this tick finds a press, 0 if not. */
uint32_t debounce_tick(struct debounce *d, uint32_t now, uint32_t level);

#endif
