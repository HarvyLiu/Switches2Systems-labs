/* vec.c: the growable array. Your work is the TODOs below. */
#include <stdint.h>
#include <stdlib.h>
#include "vec.h"

/* The growth rule from Crafting Interpreters, 14.3.1: start at 8, then double. */
#define GROW_CAPACITY(cap) ((cap) < 8 ? 8 : (cap) * 2)

/* One function for all of this file's memory (the idea is Crafting
 * Interpreters', but this one has no oldSize and does not exit on failure):
 *   reallocate(NULL, n)    a new block of n bytes, like malloc
 *   reallocate(p, n)       resize the block p to n bytes, keeping its contents
 *   reallocate(p, 0)       free the block p
 * It returns NULL when there is no memory. Then the old block is still there. */
static void *reallocate(void *ptr, size_t new_size) {
  if (new_size == 0) {
    free(ptr);
    return NULL;
  }
  return realloc(ptr, new_size);
}

Vec *vec_new(void) {
  (void)reallocate; /* TODO checkpoint 1: use it to make a Vec, and set its three fields */
  return NULL;
}

void vec_free(Vec *v) {
  (void)v; /* TODO checkpoint 1: give back the block, then the Vec */
}

int vec_push(Vec *v, int x) {
  (void)v; /* TODO checkpoint 2: grow when len == cap, then store x */
  (void)x;
  return -1;
}

int vec_get(const Vec *v, size_t i, int *out) {
  (void)v; /* TODO checkpoint 3: check i against len, then store the item */
  (void)i;
  (void)out;
  return -1;
}

int vec_reserve(Vec *v, size_t n) {
  (void)v; /* TODO challenge */
  (void)n;
  return -1;
}
