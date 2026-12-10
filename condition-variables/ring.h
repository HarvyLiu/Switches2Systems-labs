/*
 * ring.h: the ring buffer from Part 19 (device-interrupts), holding ints
 * instead of key bytes. Nothing else changed: head is the next free slot,
 * tail the oldest item, empty when head == tail, full when one more item
 * would make head catch up with tail, so it holds at most RING_SIZE - 1.
 *
 * In Part 19 the ring was safe with no lock, because it had one writer per
 * index and the handler ran whole on one CPU. With several threads on
 * several cores neither is true, so the ring itself has no lock and no
 * waiting: bq.c adds both.
 */
#ifndef RING_H
#define RING_H

#include <stdint.h>

#define RING_SIZE 16    /* a power of two, so i & (RING_SIZE - 1) wraps an index */

struct ring {
  uint32_t head;          /* the next free slot (only ring_put writes it) */
  uint32_t tail;          /* the oldest item (only ring_get writes it) */
  int buf[RING_SIZE];
};

/* Add v. Returns 1, or 0 if the ring was full (nothing is stored). */
int ring_put(struct ring *r, int v);

/* Take the oldest item into *v. Returns 1, or 0 if the ring was empty. */
int ring_get(struct ring *r, int *v);

static inline int ring_empty(const struct ring *r) {
  return r->head == r->tail;
}

static inline int ring_full(const struct ring *r) {
  return ((r->head + 1) & (RING_SIZE - 1)) == r->tail;
}

#endif
