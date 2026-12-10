/* queue_nolock.c: a broken queue, for the stress test (finished; do not fix
 * it). queue_put and queue_close are right. queue_take waits correctly and
 * counts one tile less under the lock, but then lets go of the lock and
 * only after that reads the slot at tail and moves tail on. Two workers can
 * then read the same slot, and a put can write a slot before it is read.
 * make test checks that YOUR stress test notices. */
#include "queue.h"

#include <stdlib.h>

int queue_init(Queue *q, int cap) {
  q->slots = calloc((size_t)cap, sizeof *q->slots);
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
  pthread_mutex_lock(&q->lock);
  while (q->count == q->cap)
    pthread_cond_wait(&q->not_full, &q->lock);
  q->slots[q->head] = tile;
  q->head = (q->head + 1) % q->cap;
  q->count++;
  pthread_cond_signal(&q->not_empty);
  pthread_mutex_unlock(&q->lock);
}

int queue_take(Queue *q) {
  pthread_mutex_lock(&q->lock);
  while (q->count == 0 && !q->closed)
    pthread_cond_wait(&q->not_empty, &q->lock);
  if (q->count == 0) {
    pthread_mutex_unlock(&q->lock);
    return -1;
  }
  q->count--;
  pthread_cond_signal(&q->not_full);
  pthread_mutex_unlock(&q->lock);
  int tile = q->slots[q->tail];            /* the bug: after the unlock */
  q->tail = (q->tail + 1) % q->cap;
  return tile;
}

void queue_close(Queue *q) {
  pthread_mutex_lock(&q->lock);
  q->closed = 1;
  pthread_cond_broadcast(&q->not_empty);
  pthread_mutex_unlock(&q->lock);
}
