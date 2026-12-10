/*
 * ring.c: the two sides of the ring buffer (ring.h).
 *
 * TODO 1: write ring_put and ring_get, then make test-ring.
 *   - Keep head and tail between 0 and RING_SIZE - 1: the index after i
 *     is (i + 1) & (RING_SIZE - 1).
 *   - ring_put: if the index after head is tail, the ring is full: return
 *     0. Otherwise store c at buf[head], move head on, and return 1.
 *   - ring_get: if head == tail, the ring is empty: return -1. Otherwise
 *     take the key at buf[tail], move tail on, and return the key.
 * Only ring_put may store to head, and only ring_get to tail: one writer
 * for each index is what makes the ring safe to share with the handler.
 */
#include "ring.h"

int ring_put(struct ring *r, uint8_t c) {
  (void)r;
  (void)c;
  return 0;
}

int ring_get(struct ring *r) {
  (void)r;
  return -1;
}
