/* timer.h: time between two readings of the board timer (timer.c), pure
 * logic: no registers. */
#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

/* The microseconds from the reading start to the later reading now. Right
 * even when the timer wrapped around from 0xFFFFFFFF to 0 in between, as
 * long as less than 2^32 us (about 71.6 minutes) passed. */
uint32_t elapsed(uint32_t now, uint32_t start);

#endif
