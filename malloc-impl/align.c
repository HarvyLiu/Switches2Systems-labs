/* align.c: the alignment malloc must give (given; for the chapter). */
#include <stdalign.h>
#include <stddef.h>
#include <stdio.h>

_Static_assert(alignof(max_align_t) == 16, "this lab expects 16");

int main(void) {
  printf("alignof(max_align_t) = %zu\n", alignof(max_align_t));
  return 0;
}
