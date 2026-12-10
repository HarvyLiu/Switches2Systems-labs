/* demo: print one result from every function in the kit. */
#include <stdio.h>
#include "kit.h"

int main(void) {
  int x = 3;
  int y = 7;
  int q = 0;
  int r = 0;
  printf("max2(7, 3) = %d\n", max2(7, 3));
  printf("sum_to(10) = %d\n", sum_to(10));
  printf("fact(5) = %d\n", fact(5));
  printf("count_ones(0xB5) = %d\n", count_ones(0xB5));
  printf("brightest(0x336699) = 0x%X\n", brightest(0x336699));
  swap(&x, &y);
  printf("swap: x = %d, y = %d\n", x, y);
  printf("span(7, 3) = %d\n", span(7, 3));
  divide(17, 5, &q, &r);
  printf("divide(17, 5): q = %d, r = %d\n", q, r);
  return 0;
}
