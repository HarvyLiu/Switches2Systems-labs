/* sbuf.h: a bounded buffer of ints, shared by threads, guarded by three
 * semaphores. You write sbuf_put and sbuf_get in sbuf.c. */
#ifndef SBUF_H
#define SBUF_H

#include <semaphore.h>

typedef struct {
  int *slot;   /* n slots, used as a ring */
  int n;
  int front;   /* the next slot to take an item from */
  int rear;    /* the next slot to put an item into */
  sem_t mutex; /* 1: guards slot, front and rear */
  sem_t empty; /* how many slots are free */
  sem_t full;  /* how many slots hold an item */
} sbuf_t;

/* Make an empty buffer of n slots. Returns 0, or -1 if malloc fails. */
int sbuf_init(sbuf_t *sp, int n);
void sbuf_free(sbuf_t *sp);

/* Put item into the buffer. If every slot is full, wait for a free one. */
void sbuf_put(sbuf_t *sp, int item);

/* Take the oldest item out of the buffer. If it is empty, wait for one. */
int sbuf_get(sbuf_t *sp);

#endif
