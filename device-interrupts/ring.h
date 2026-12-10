/*
 * ring.h: a ring buffer of keys, for one writer and one reader.
 *
 * The key interrupt handler puts keys in at head; main takes them out at
 * tail. Each index has exactly one writer: only ring_put changes head, and
 * only ring_get changes tail. The ring is empty when head == tail, and full
 * when one more key would make head catch up with tail, so it holds at most
 * RING_SIZE - 1 keys.
 *
 * TODO 2 (after make test-ring passes): head, tail and buf are shared with
 * the interrupt handler. Mark all three volatile, then make test-volatile.
 */
#ifndef RING_H
#define RING_H

#include <stdint.h>

#define RING_SIZE 16    /* a power of two, so i & (RING_SIZE - 1) wraps an index */

struct ring {
  uint32_t head;            /* the next free slot (only ring_put writes it) */
  uint32_t tail;            /* the oldest key (only ring_get writes it) */
  uint8_t buf[RING_SIZE];
};

/* The handler's side: add c. Returns 1, or 0 if the ring was full (c is dropped). */
int ring_put(struct ring *r, uint8_t c);

/* main's side: take the oldest key. Returns it, or -1 if the ring is empty. */
int ring_get(struct ring *r);

static inline int ring_empty(const struct ring *r) {
  return r->head == r->tail;
}

#endif
