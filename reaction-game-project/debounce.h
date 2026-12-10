/*
 * debounce.h: the button's edges and the 10 ms tick in, presses out.
 * Pure logic: no registers, so tests/test_debounce.c can test it on your
 * own computer. main.c calls debounce_edge() from the button's interrupt,
 * for every edge, rising or falling, and debounce_tick() from the tick's.
 *
 * The rule is crossing-project's (the course's own): every edge restarts
 * the quiet time. Once the button has been quiet, with no edge at all, for
 * at least QUIET_MS, its level is settled: if it settled at a new level,
 * and that level is 0 (pressed: the switch connects the pin to ground),
 * that is one press.
 *
 * One thing is new: a press is reported QUIET_MS or more after it began,
 * which would make every reaction time at least 20 ms too long. So the
 * debounce also remembers when the burst of edges BEGAN, and reports that.
 */
#ifndef DEBOUNCE_H
#define DEBOUNCE_H

#include <stdint.h>

#define QUIET_MS 20u   /* 20 ms with no edge: the level has settled */

struct debounce {
  uint32_t last_edge;    /* the time (ms) of the last edge */
  uint32_t first_edge;   /* the time (ms) of the first edge of this burst */
  uint32_t settled;      /* the last settled level: 1 up, 0 pressed */
};

/* Start with the button settled at `level` (1: up), as if its last edge
 * were QUIET_MS ago. */
void debounce_init(struct debounce *d, uint32_t now, uint32_t level);

/* An edge of the button at time now (ms). */
void debounce_edge(struct debounce *d, uint32_t now);

/* A tick at time now (ms), with the button's level now (0 or 1). Returns 1
 * if this tick finds a press, and then puts the time the press began (its
 * burst's first edge) in *began; returns 0 if not. */
uint32_t debounce_tick(struct debounce *d, uint32_t now, uint32_t level, uint32_t *began);

#endif
