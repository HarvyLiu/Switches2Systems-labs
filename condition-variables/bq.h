/*
 * bq.h: a bounded queue that threads can share. It is the ring from Part 19
 * plus one lock and two condition variables.
 *
 * bq_put waits while the ring is full, and bq_get waits while it is empty,
 * so neither ever fails. Any number of threads may call either one.
 */
#ifndef BQ_H
#define BQ_H

#include <pthread.h>
#include "ring.h"

struct bq {
  struct ring r;              /* look at it or change it only with m held */
  pthread_mutex_t m;
  pthread_cond_t not_full;    /* bq_put sleeps here while the ring is full */
  pthread_cond_t not_empty;   /* bq_get sleeps here while the ring is empty */
};

void bq_init(struct bq *q);
void bq_destroy(struct bq *q);

/* Add v; if the ring is full, sleep until there is room. */
void bq_put(struct bq *q, int v);

/* Take the oldest item; if the ring is empty, sleep until there is one. */
int bq_get(struct bq *q);

#endif
