/* queue.h: a bounded work queue of tile numbers, shared by threads.
 *
 * It is the ring buffer of Part 19, with three changes: one lock guards
 * every field, so one count can tell full from empty and all cap slots are
 * used; a take waits on not_empty and a put waits on not_full, instead of
 * giving up; and queue_close says that no more tiles will come. */
#ifndef QUEUE_H
#define QUEUE_H

#include <pthread.h>

typedef struct {
  int *slots;              /* cap tile numbers, on the heap */
  int cap;                 /* how many slots there are */
  int head;                /* the slot the next put writes */
  int tail;                /* the slot the next take reads */
  int count;               /* how many slots hold a tile */
  int closed;              /* 1 after queue_close: no more puts */
  pthread_mutex_t lock;    /* guards every field above */
  pthread_cond_t not_empty; /* a take waits here while count is 0 */
  pthread_cond_t not_full;  /* a put waits here while count is cap */
} Queue;

/* An empty, open queue with cap slots (cap at least 1).
 * Returns 0, or -1 if there is no memory. Written for you. */
int queue_init(Queue *q, int cap);

/* Free the slots, the lock and the condition variables. Call it only when
 * no thread uses the queue any more. Written for you. */
void queue_destroy(Queue *q);

/* Add tile to the queue, at head. While the queue is full, wait.
 * Never called after queue_close. */
void queue_put(Queue *q, int tile);

/* Take the oldest tile, at tail, and return it. While the queue is empty
 * and open, wait. When it is empty and closed, return -1 at once. */
int queue_take(Queue *q);

/* No more puts will come. Every take that waits now, or comes later, gets
 * the tiles that are left and then -1. */
void queue_close(Queue *q);

#endif
