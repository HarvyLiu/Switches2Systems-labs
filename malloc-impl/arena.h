/* arena.h: where the allocator gets its bytes (given; a course file).
 *
 * Two files define these four functions; a program links exactly one:
 *   arena_static.c  a private 1 MiB array (the tests, checkpoints 1-3)
 *   arena_sbrk.c    the process's own heap, grown with sbrk (checkpoint 4)
 * Your allocator calls only these, never sbrk itself.
 */
#ifndef ARENA_H
#define ARENA_H
#include <stddef.h>

/* Like sbrk(n): moves the top of the arena up by n bytes and returns the
   old top (the first of the n new bytes). arena_grow(0) returns the top
   and moves nothing. When there is no room it returns NULL, sets errno to
   ENOMEM and moves nothing. */
void *arena_grow(size_t n);

/* The arena's first byte (where the first arena_grow call started; NULL
   before any call), and one past the last byte handed out so far. */
char *arena_lo(void);
char *arena_hi(void);

/* arena_static.c: forget every byte handed out (the next arena_grow starts
   at the first byte again). arena_sbrk.c: does nothing. */
void arena_reset(void);

#endif
