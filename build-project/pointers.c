/* pointers.c: functions that work through pointers (Part 11). */
#include <stddef.h>
#include "kit.h"

void swap(int *a, int *b) {
  int *tmp = a;
  a = b;
  b = tmp;
}

int span(int x, int y) {
  if (x > y) {
    swap(&x, &y);
  }
  return y - x;
}

void divide(int n, int d, int *quot, int *rem) {
  *quot = n / d;
  if (rem != NULL) {
    *rem = n % d;
  }
}
