/* arena_static.c: the arena is one private 16 MiB array (given; a course
   file). No system call: the same offsets on every run and every machine,
   and the tests can run under AddressSanitizer. */
#include "arena.h"
#include <errno.h>

#define ARENA_BYTES (16u << 20) /* 16 MiB */

/* _Alignas(16): the array starts at an address that is a multiple of 16. */
static _Alignas(16) char arena[ARENA_BYTES];
static size_t top = 0; /* bytes handed out so far */

void *arena_grow(size_t n) {
  if (n > ARENA_BYTES - top) {
    errno = ENOMEM;
    return NULL;
  }
  char *old = arena + top;
  top += n;
  return old;
}

char *arena_lo(void) { return arena; }
char *arena_hi(void) { return arena + top; }
void arena_reset(void) { top = 0; }
