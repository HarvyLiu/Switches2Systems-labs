/*
 * debounce.h: a debounce filter for one button (debounce.c). Pure logic: no
 * registers, so make test can run it on your own computer.
 *
 * The program reads the button about once a millisecond and gives each
 * reading (a sample) to debounce_step(): 1 = pressed, 0 = released. The
 * filter keeps the button's accepted state. The rule (the course's own
 * "quiet time" rule): a change is accepted only after DEBOUNCE_SAMPLES
 * samples in a row have read the new state. Any sample that reads the
 * accepted state again starts the count from 0.
 */
#ifndef DEBOUNCE_H
#define DEBOUNCE_H

#include <stdint.h>

/* 10 samples about 1 ms apart: about 9 ms or more of the same reading. */
#define DEBOUNCE_SAMPLES 10u

struct debounce {
  uint32_t stable;   /* the accepted state: 1 = pressed, 0 = released */
  uint32_t count;    /* samples in a row that read the other state */
};

/* Start released, with no samples counted. */
void debounce_init(struct debounce *d);

/* Feed one sample (1 = pressed, 0 = released). Returns 1 on the sample at
 * which a press is accepted, and 0 on every other sample. */
uint32_t debounce_step(struct debounce *d, uint32_t pressed);

#endif
