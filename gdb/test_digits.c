/* test_digits: checks the functions in digits.c. One line per test; exits 1 if any fails. */
#include <stdio.h>
#include "digits.h"

static int failures = 0;

static void check(const char *name, int got, int want) {
  if (got == want) {
    printf("PASS  %s\n", name);
  } else {
    printf("FAIL  %s: got %d, want %d\n", name, got, want);
    failures++;
  }
}

int main(void) {
  int lo, hi;
  check("digit_count(7)", digit_count(7), 1);
  check("digit_count(1234)", digit_count(1234), 4);
  check("digit_sum(1234)", digit_sum(1234), 10);
  check("digit_sum(7)", digit_sum(7), 7);
  check("digit_sum(909)", digit_sum(909), 18);
  min_max_digit(1234, &lo, &hi);
  check("smallest digit of 1234", lo, 1);
  check("largest digit of 1234", hi, 4);
  min_max_digit(7, &lo, &hi);
  check("smallest digit of 7", lo, 7);
  check("largest digit of 7", hi, 7);
  min_max_digit(5096, &lo, &hi);
  check("smallest digit of 5096", lo, 0);
  check("largest digit of 5096", hi, 9);
  return failures == 0 ? 0 : 1;
}
