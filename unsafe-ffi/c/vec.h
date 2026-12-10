/* vec.h: a growable array of ints, for the vector project (Part 14).
 *
 * A Vec keeps its items in one block on the heap. len is how many items are
 * in use and cap is how many fit, so len <= cap always. The block is NULL
 * (and cap is 0) until the first push. */
#ifndef VEC_H
#define VEC_H

#include <stddef.h>

typedef struct {
  int *data;
  size_t len;
  size_t cap;
} Vec;

/* A new, empty Vec with no items and no room yet (data NULL, len 0, cap 0).
 * Returns NULL if there is no memory. */
Vec *vec_new(void);

/* Give back everything vec_new and vec_push took: the block, and the Vec.
 * vec_free(NULL) does nothing. */
void vec_free(Vec *v);

/* Add x at the end. When the block is full, grow it first: the new capacity
 * is 8 when cap is below 8, and twice cap otherwise. Returns 0 on success,
 * and -1 if there is no memory (the Vec is then exactly as it was). */
int vec_push(Vec *v, int x);

/* Store item i in *out and return 0. When i is not below len, return -1 and
 * leave *out alone: the room between len and cap does not count. */
int vec_get(const Vec *v, size_t i, int *out);

/* Challenge: make room for at least n items (cap >= n), without changing
 * len. Returns 0 on success. Returns -1 if there is no memory, or if
 * n * sizeof(int) would not fit in a size_t (check before multiplying). */
int vec_reserve(Vec *v, size_t n);

#endif
