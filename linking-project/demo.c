/*
 * demo.c: make run. Calls each function of calls.s once and prints what
 * it returns, so you can see them work on your emulator. (make test does
 * the checking.) A function calls.s does not define yet is the tests'
 * weak stand-in, which returns 0.
 */
#include <stdint.h>

#include "calls.h"
#include "console.h"

static const uint32_t words[4] = {1, 2, 3, 4};
static const int32_t in[3] = {5, -6, 7};
static int32_t out[3];

static void show(const char *what, uint32_t v) {
  put_str(what);
  put_hex(v);
  put_char('\n');
}

int main(void) {
  show("sum_words({1, 2, 3, 4}, 4)       = ", sum_words(words, 4));
  uint64_t w = mul_wide(0x80000000u, 6);
  show("mul_wide(0x80000000, 6), high   = ", (uint32_t)(w >> 32));
  show("mul_wide(0x80000000, 6), low    = ", (uint32_t)w);
  show("sum9(1, 2, ..., 9)               = ", (uint32_t)sum9(1, 2, 3, 4, 5, 6, 7, 8, 9));
  show("sum_squares(3)                   = ", sum_squares(3));
  map_ints(negate, in, out, 3);
  put_str("map_ints(negate, {5, -6, 7}, out, 3): out =");
  for (int i = 0; i < 3; i++) {
    put_char(' ');
    put_hex((uint32_t)out[i]);
  }
  put_char('\n');
  show("get_scale()                      = ", get_scale());
  bump_count();
  bump_count();
  show("count after bump_count() twice   = ", count);
  show("asm_primes[4]                    = ", asm_primes[4]);
  return 0;
}
