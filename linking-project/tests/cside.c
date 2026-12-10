/* tests/cside.c: the C functions and variables calls.s uses (do not edit). */
#include <stdint.h>

#include "../calls.h"

void scribble(void); /* tests/harness.s */

/* scale comes 0x9a0 bytes after a 4096-byte boundary, wherever the linker
   puts this section (the Makefile builds this file with
   -fno-toplevel-reorder, so the two stay in this order). get_scale()
   reads it with %hi and %lo; make relocs shows the numbers the linker
   filled in. */
__attribute__((section(".data.scale"), aligned(4096)))
uint32_t scale_pad[0x9a0 / 4] = {1};
__attribute__((section(".data.scale")))
uint32_t scale = 0x12345;

uint32_t count;        /* bump_count() adds 1 to it, through la */
uint32_t square_calls; /* how many times square() ran */

/* x * x, like any C function; but first scribble() leaves junk in every
   register a caller may not rely on, as a bigger function could. */
uint32_t square(uint32_t x) {
  scribble();
  square_calls++;
  return x * x;
}

int32_t negate(int32_t x) {
  scribble();
  return -x;
}
