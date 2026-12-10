/* sum.c: a small C file to build twice, for rv32im and for rv32imc, and
 * compare (make sizes, make dump). It is not part of the chip program. */
#include <stdint.h>

uint32_t sum_words(const uint32_t *a, int n) {
  uint32_t s = 0;
  for (int i = 0; i < n; i++) s += a[i];
  return s;
}

int count_set(uint32_t v) {
  int c = 0;
  while (v) { c += (int)(v & 1u); v >>= 1; }
  return c;
}
