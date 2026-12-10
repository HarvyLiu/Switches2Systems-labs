/*
 * digits.c: facts about the decimal digits of a number.
 *
 * digits.h says what each function should do. Two of them have a bug:
 * make test shows which tests fail, and gdb helps you see why.
 *
 * Build with make, which compiles with -g for gdb.
 */
#include "digits.h"

int digit_count(int n) {
  int count = 1;
  while (n > 9) {
    n = n / 10;
    count++;
  }
  return count;
}

int digit_sum(int n) {
  int sum = 0;
  while (n > 9) {
    sum = sum + n % 10;
    n = n / 10;
  }
  return sum;
}

void min_max_digit(int n, int *lo, int *hi) {
  *lo = 0;
  *hi = 0;
  while (n > 0) {
    int d = n % 10;
    if (d < *lo) {
      *lo = d;
    }
    if (d > *hi) {
      *hi = d;
    }
    n = n / 10;
  }
}
