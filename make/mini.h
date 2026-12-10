/* mini.h: the functions in libmini, the small library of this lab. */
#ifndef MINI_H
#define MINI_H

/* x, but never below lo or above hi. */
int clamp(int x, int lo, int hi);

/* How many decimal digits n has: 7 has 1, 42 has 2, 0 has 1. */
int count_digits(unsigned n);

#endif
