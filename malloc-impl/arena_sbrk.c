/* arena_sbrk.c: the arena is the process's own heap, grown with sbrk
   (given; a course file). Used when your allocator replaces malloc.

   sbrk is in no current C or POSIX standard (POSIX.1-2001 removed it),
   and under -std=c17 -D_POSIX_C_SOURCE=200809L glibc's <unistd.h> does not
   declare it; _DEFAULT_SOURCE turns the declaration on (man 2 brk). This
   file defines it itself, before any #include. Without it, the Makefile's
   -Werror=implicit-function-declaration stops the build. */
#define _DEFAULT_SOURCE
#include "arena.h"
#include <errno.h>
#include <stdint.h>
#include <unistd.h>

static char *lo = NULL; /* where the first arena_grow started */

void *arena_grow(size_t n) {
  if (n > INTPTR_MAX) {
    errno = ENOMEM;
    return NULL;
  }
  void *old = sbrk((intptr_t)n);
  if (old == (void *)-1) return NULL; /* sbrk has set errno to ENOMEM */
  if (lo == NULL) lo = old;
  return old;
}

char *arena_lo(void) { return lo; }
char *arena_hi(void) { return sbrk(0); }
void arena_reset(void) { /* the break never moves back here */ }
