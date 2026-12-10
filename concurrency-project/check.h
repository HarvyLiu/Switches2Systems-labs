/* check.h: the stress test's check of one round. */
#ifndef CHECK_H
#define CHECK_H

#include "image.h"

/* After one round: count[t] is how many times tile t was done, out is the
 * picture the workers made, and ref is the one-thread answer.
 * If every count is 1 and out equals ref byte for byte, print nothing and
 * return 0. Otherwise print ONE line for the first problem and return 1:
 *   FAIL  round R: tile T was done N times (want 1)
 *   FAIL  round R: the picture differs from the one-thread result */
int check_round(int round, const int *count, int ntiles, const Image *out, const Image *ref);

#endif
