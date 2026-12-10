/*
 * bq.c: the bounded queue (bq.h). You write bq_put and bq_get.
 *
 * The starter calls the ring with no lock and no waiting, so it works for
 * one thread and fails as soon as two share the queue. make test shows it.
 */
#include <stdio.h>
#include <stdlib.h>
#include "bq.h"

void bq_init(struct bq *q) {
  q->r.head = q->r.tail = 0;
  pthread_mutex_init(&q->m, NULL);
  pthread_cond_init(&q->not_full, NULL);
  pthread_cond_init(&q->not_empty, NULL);
}

void bq_destroy(struct bq *q) {
  pthread_cond_destroy(&q->not_empty);
  pthread_cond_destroy(&q->not_full);
  pthread_mutex_destroy(&q->m);
}

/* Something that must never happen happened: say what, and stop. */
static void bq_bug(const char *what) {
  fprintf(stderr, "BUG: %s\n", what);
  exit(3);
}

/*
 * TODO 1: make bq_put safe for many threads.
 *   take q->m;
 *   while the ring is full (ring_full), wait on q->not_full;
 *   ring_put (it cannot fail now; keep the check anyway);
 *   signal q->not_empty, because the ring now has an item;
 *   let go of q->m.
 */
void bq_put(struct bq *q, int v) {
  if (!ring_put(&q->r, v))
    bq_bug("put into a full ring");
}

/*
 * TODO 2: bq_get, the mirror image: wait on q->not_empty while the ring is
 * empty (ring_empty), and signal q->not_full after you took an item.
 */
int bq_get(struct bq *q) {
  int v;
  if (!ring_get(&q->r, &v))
    bq_bug("get from an empty ring");
  return v;
}
