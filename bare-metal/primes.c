/*
 * primes.c: print the primes below 100 in decimal (emu-project).
 *
 * There is no printf here, so put_dec has to turn a number into its
 * decimal digits itself:
 *   n % 10 is the last digit, and n / 10 is what is left of n.
 * The digits come out last digit first, so keep them in a small array
 * and print the array backward. (A uint32_t has at most 10 digits.)
 *
 *   make run PROG=primes      run it on your emulator
 *   make test-project         compare with tests/primes.out
 *
 * TODO (emu-project): write put_dec. Watch out for 0: it has one digit.
 */
#include <stdint.h>
#include "console.h"

/* n in decimal, such as 0, 7, 305 or 4294967295. */
static void put_dec(uint32_t n) {
  (void)n;   /* TODO: replace this line */
}

/* Is n a prime: a whole number above 1 that only 1 and n divide? */
static int is_prime(uint32_t n) {
  if (n < 2) return 0;
  for (uint32_t d = 2; d * d <= n; d++) {
    if (n % d == 0) return 0;
  }
  return 1;
}

int main(void) {
  /* First, some numbers that test put_dec. */
  static const uint32_t checks[] = { 0, 7, 10, 305, 4294967295u };
  put_str("put_dec:");
  for (int i = 0; i < 5; i++) {
    put_char(' ');
    put_dec(checks[i]);
  }
  put_char('\n');

  put_str("primes below 100:");
  uint32_t count = 0;
  for (uint32_t n = 2; n < 100; n++) {
    if (is_prime(n)) {
      put_char(' ');
      put_dec(n);
      count++;
    }
  }
  put_char('\n');
  put_dec(count);
  put_str(" primes\n");
  return 0;
}
