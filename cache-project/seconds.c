/* seconds.c: clock_gettime is POSIX, not ISO C, so ask for POSIX first. */
#define _POSIX_C_SOURCE 200809L
#include <time.h>

#include "seconds.h"

double seconds(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t); /* never jumps when the clock is set */
  return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}
