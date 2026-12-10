/* vec.c: the growable array (reference solution). */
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
  Vec *v = reallocate(NULL, sizeof *v);
  if (v == NULL) return NULL;
  v->data = NULL;
  v->len = 0;
  v->cap = 0;
  return v;
}

void vec_free(Vec *v) {
  if (v == NULL) return;
  reallocate(v->data, 0);
  reallocate(v, 0);
}

int vec_push(Vec *v, int x) {
  if (v->len == v->cap) {
    size_t new_cap = GROW_CAPACITY(v->cap);
    int *bigger = reallocate(v->data, new_cap * sizeof *v->data);
    if (bigger == NULL) return -1; /* v->data is still the old block */
    v->data = bigger;
    v->cap = new_cap;
  }
  v->data[v->len] = x;
  v->len++;
  return 0;
}

int vec_get(const Vec *v, size_t i, int *out) {
  if (i >= v->len) return -1;
  *out = v->data[i];
  return 0;
}

int vec_reserve(Vec *v, size_t n) {
  if (n <= v->cap) return 0;
  if (n > SIZE_MAX / sizeof *v->data) return -1;
  int *bigger = reallocate(v->data, n * sizeof *v->data);
  if (bigger == NULL) return -1;
  v->data = bigger;
  v->cap = n;
  return 0;
}
