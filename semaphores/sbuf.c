/* sbuf.c: the bounded buffer. sbuf_init and sbuf_free are given.
 *
 * TODO (checkpoint 2): sbuf_put and sbuf_get below move the item and the
 * ring index, but they never wait and never guard anything. Add the
 * semaphore calls, three to each function:
 *   - sbuf_put waits for a free slot (empty), then for the mutex; after the
 *     put it gives the mutex back and posts one more item (full).
 *   - sbuf_get is the mirror image: wait for an item (full), then the mutex;
 *     after the get, give the mutex back and post one more free slot (empty).
 * Keep the mutex on the inside, around the ring code only. */
#include <stdlib.h>
#include "sbuf.h"

int sbuf_init(sbuf_t *sp, int n) {
  sp->slot = calloc((size_t)n, sizeof sp->slot[0]);
  if (!sp->slot) return -1;
  sp->n = n;
  sp->front = sp->rear = 0;
  sem_init(&sp->mutex, 0, 1); /* 1: works as a lock */
  sem_init(&sp->empty, 0, n); /* every slot is free */
  sem_init(&sp->full, 0, 0);  /* no items yet */
  return 0;
}

void sbuf_free(sbuf_t *sp) {
  sem_destroy(&sp->mutex);
  sem_destroy(&sp->empty);
  sem_destroy(&sp->full);
  free(sp->slot);
  sp->slot = NULL;
}

void sbuf_put(sbuf_t *sp, int item) {
  sp->slot[sp->rear] = item;
  sp->rear = (sp->rear + 1) % sp->n;
}

int sbuf_get(sbuf_t *sp) {
  int item = sp->slot[sp->front];
  sp->front = (sp->front + 1) % sp->n;
  return item;
}
