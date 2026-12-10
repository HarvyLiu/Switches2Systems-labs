/* digits: print a few facts about the decimal digits of some numbers. */
#include <stdio.h>
#include "digits.h"

void report(int n) {
  int count = digit_count(n);
  int sum = digit_sum(n);
  int lo, hi;
  min_max_digit(n, &lo, &hi);
  printf("%d: count %d, sum %d, smallest %d, largest %d\n", n, count, sum, lo, hi);
}

int main(void) {
  report(1234);
  report(7);
  return 0;
}
