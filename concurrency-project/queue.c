/* queue.c: the bounded work queue. Checkpoint 1: write queue_put,
 * queue_take and queue_close. */
#include "queue.h"

#include <stdlib.h>

int queue_init(Queue *q, int cap) {
  q->slots = malloc(sizeof *q->slots * (size_t)cap);
  if (q->slots == NULL) return -1;
  q->cap = cap;
  q->head = q->tail = q->count = 0;
  q->closed = 0;
  pthread_mutex_init(&q->lock, NULL);
  pthread_cond_init(&q->not_empty, NULL);
  pthread_cond_init(&q->not_full, NULL);
  return 0;
}

void queue_destroy(Queue *q) {
  pthread_cond_destroy(&q->not_full);
  pthread_cond_destroy(&q->not_empty);
  pthread_mutex_destroy(&q->lock);
  free(q->slots);
  q->slots = NULL;
}

void queue_put(Queue *q, int tile) {
  /* TODO (checkpoint 1): lock; while the queue is full, wait on not_full;
   * store tile at head, move head on (it wraps at cap), count one more;
   * signal not_empty; unlock. */
  (void)q;
  (void)tile;
}

int queue_take(Queue *q) {
  /* TODO (checkpoint 1): lock; while it is empty and not closed, wait on
   * not_empty; if it is still empty, it is closed: unlock and return -1.
   * Otherwise read the tile at tail, move tail on, count one less, signal
   * not_full, unlock, and return the tile. */
  (void)q;
  return -1;
}

void queue_close(Queue *q) {
  /* TODO (checkpoint 1): lock; set closed; wake the takes that wait on
   * not_empty (the chapter says how); unlock. */
  (void)q;
}
