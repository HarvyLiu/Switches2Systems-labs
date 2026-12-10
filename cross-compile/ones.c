/* ones: count the 1 bits in x, the challenge card from Part 10. */
#include <stdint.h>

uint32_t ones(uint32_t x) {
  uint32_t count = 0;
  while (x != 0) {
    count = count + (x & 1);
    x = x >> 1;
  }
  return count;
}
