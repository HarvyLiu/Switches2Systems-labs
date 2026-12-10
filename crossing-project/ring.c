/*
 * ring.c: the two sides of the ring buffer (ring.h), as you wrote them in
 * Part 19.
 *
 * ring_put runs only in the interrupt handler, and ring_get only in main.
 * ring_put is the only function that stores to head, and ring_get the only
 * one that stores to tail: one writer for each index.
 */
#include "ring.h"

int ring_put(struct ring *r, uint8_t c) {
  uint32_t next = (r->head + 1) & (RING_SIZE - 1);
  if (next == r->tail)
    return 0;                  /* full: drop the new byte */
  r->buf[r->head] = c;
  r->head = next;
  return 1;
}

int ring_get(struct ring *r) {
  uint32_t t = r->tail;
  if (r->head == t)
    return -1;                 /* empty */
  int c = r->buf[t];
  r->tail = (t + 1) & (RING_SIZE - 1);
  return c;
}
