/* demo.c: watch your allocator's blocks (given; for the chapter):
   make demo && ./demo. Uses the private arena, like the tests. */
#include "arena.h"
#include "myalloc.h"
#include <stdio.h>

static long off(void *p) { return p ? (long)((char *)p - arena_lo()) : -1L; }

int main(void) {
  my_init();
  char *a = my_malloc(1), *b = my_malloc(1), *c = my_malloc(24);
  printf("a at %ld, b at %ld, c at %ld\n", off(a), off(b), off(c));
  my_dump();
  my_free(b);
  printf("after my_free(b):\n");
  my_dump();
  printf("my_check: %d problems\n", my_check());
  return 0;
}
