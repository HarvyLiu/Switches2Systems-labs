/* check.c: checkpoint 3, the check that makes the stress test a test. */
#include "check.h"

#include <stdio.h>
#include <string.h>

int check_round(int round, const int *count, int ntiles, const Image *out, const Image *ref) {
  /* TODO (checkpoint 3): look at count[0] to count[ntiles - 1] first, then
   * compare the pictures with memcmp (image_bytes gives their size). Print
   * exactly the lines check.h shows. */
  (void)round;
  (void)count;
  (void)ntiles;
  (void)out;
  (void)ref;
  return 0;
}
