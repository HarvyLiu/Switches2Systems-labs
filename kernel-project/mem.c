/*
 * mem.c: memset, memcpy, memmove and memcmp for the kernel (given; the same
 * file as in labs/bare-metal). gcc may call these four by itself, even with
 * -ffreestanding, for example to fill a local array that starts as {0}.
 *
 * The tasks cannot call them: a task may only run code in its own slot
 * (PMP). So the Makefile compiles the tasks with
 * -fno-tree-loop-distribute-patterns, which stops gcc from turning a loop
 * into a call to memset or memcpy.
 */
#include <stddef.h>

void *memset(void *dest, int c, size_t n) {
  unsigned char *d = dest;
  for (size_t i = 0; i < n; i++) d[i] = (unsigned char)c;
  return dest;
}

/* The two areas must not overlap, but they may be the same area: gcc
 * expects memcpy(p, p, n) to work. Copying each byte onto itself does. */
void *memcpy(void *dest, const void *src, size_t n) {
  unsigned char *d = dest;
  const unsigned char *s = src;
  for (size_t i = 0; i < n; i++) d[i] = s[i];
  return dest;
}

/* Like memcpy, but the two areas may overlap. When dest comes after src,
 * copy from the end, so no byte is overwritten before it is copied. */
void *memmove(void *dest, const void *src, size_t n) {
  unsigned char *d = dest;
  const unsigned char *s = src;
  if (d < s) {
    for (size_t i = 0; i < n; i++) d[i] = s[i];
  } else {
    for (size_t i = n; i > 0; i--) d[i - 1] = s[i - 1];
  }
  return dest;
}

/* Compare as unsigned bytes: negative, 0 or positive, like strcmp. */
int memcmp(const void *a, const void *b, size_t n) {
  const unsigned char *p = a;
  const unsigned char *q = b;
  for (size_t i = 0; i < n; i++) {
    if (p[i] != q[i]) return p[i] < q[i] ? -1 : 1;
  }
  return 0;
}
