/* numbers.c: functions on plain numbers (Part 10). */
#include "kit.h"

int max2(int a, int b) {
  if (a > b) {
    return a;
  }
  return b;
}

int sum_to(int n) {
  int total = 0;
  for (unsigned i = 1; i <= n; i = i + 1) {
    total = total + i;
  }
  return total;
}

int fact(int n) {
  if (n <= 1) {
    return 1;
  }
  return n * fact(n - 1);
}

int count_ones(uint32_t x) {
  int count = 0;
  while (x != 0) {
    count = count + (x & 1);
    x = x >> 1;
  }
  return count;
}
