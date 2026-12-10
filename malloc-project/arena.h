/* arena.h: where the allocator gets its bytes (given; a course file, the
 * same four functions as in labs/malloc-impl).
 *
 * Here the arena is one private 16 MiB array (arena_static.c): the
 * project's traces need more room than 41.2's 1 MiB. Your allocator calls
 * only these, never sbrk or the C library's malloc itself.
 */
#ifndef ARENA_H
#define ARENA_H
#include <stddef.h>

/* Like sbrk(n): moves the top of the arena up by n bytes and returns the
   old top (the first of the n new bytes). arena_grow(0) returns the top
   and moves nothing. When there is no room it returns NULL, sets errno to
   ENOMEM and moves nothing. */
void *arena_grow(size_t n);

/* The arena's first byte, and one past the last byte handed out so far. */
char *arena_lo(void);
char *arena_hi(void);

/* Forget every byte handed out (the next arena_grow starts at the first
   byte again). The driver calls it, then my_init, before each replay. */
void arena_reset(void);

#endif
