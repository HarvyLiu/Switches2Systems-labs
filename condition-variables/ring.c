/*
 * ring.c: the two sides of the ring (ring.h), as in Part 19's solution.
 * Neither function locks or waits. Call them only with the queue's lock held.
 */
#include "ring.h"

int ring_put(struct ring *r, int v) {
  uint32_t next = (r->head + 1) & (RING_SIZE - 1);
  if (next == r->tail)
    return 0;                  /* full */
  r->buf[r->head] = v;
  r->head = next;
  return 1;
}

int ring_get(struct ring *r, int *v) {
  uint32_t t = r->tail;
  if (r->head == t)
    return 0;                  /* empty */
  *v = r->buf[t];
  r->tail = (t + 1) & (RING_SIZE - 1);
  return 1;
}
