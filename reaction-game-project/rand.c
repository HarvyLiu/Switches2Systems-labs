/*
 * rand.c: the tiny pseudo-random generator written for this course in
 * snake-project (lcg.c), unchanged. Its state is one global number; the
 * seed is where the state starts.
 */
#include "rand.h"

static unsigned state;

void course_srand(unsigned seed) {
  state = seed;
}

/* Multiply, add, and let the 32-bit result wrap around. Keep the top 16 bits. */
unsigned course_rand(void) {
  state = state * 1664525u + 1013904223u;
  return state >> 16;
}
