/* bb.c: the bounded buffer with three semaphores (OSTEP Figs 31.11-31.12).
 *
 *   ./bb            the mutex inside the waits for empty and full
 *   ./bb outside    the mutex outside them
 *
 * One producer puts 1, 2, ..., ITEMS into a buffer of SLOTS slots, then one
 * -1 for each consumer. Two consumers add up what they get and stop at -1.
 * At the end, main prints the total, which should be 1 + 2 + ... + ITEMS. */
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <string.h>

#define SLOTS 4
#define ITEMS 10000
#define CONSUMERS 2

static int buffer[SLOTS];
static int fill_ptr, use_ptr; /* next slot to fill, next slot to use */
static int outside;           /* 1: ./bb outside */

static sem_t empty;  /* how many slots are free */
static sem_t full;   /* how many slots hold an item */
static sem_t mutex;  /* 1: guards buffer, fill_ptr and use_ptr */

static void put(int v) {
  buffer[fill_ptr] = v;
  fill_ptr = (fill_ptr + 1) % SLOTS;
}

static int get(void) {
  int v = buffer[use_ptr];
  use_ptr = (use_ptr + 1) % SLOTS;
  return v;
}

static void produce(int v) {
  if (!outside) {
    sem_wait(&empty);  /* wait for a free slot */
    sem_wait(&mutex);
    put(v);
    sem_post(&mutex);
    sem_post(&full);   /* one more item */
  } else {
    sem_wait(&mutex);
    sem_wait(&empty);
    put(v);
    sem_post(&full);
    sem_post(&mutex);
  }
}

static int consume(void) {
  int v;
  if (!outside) {
    sem_wait(&full);   /* wait for an item */
    sem_wait(&mutex);
    v = get();
    sem_post(&mutex);
    sem_post(&empty);  /* one more free slot */
  } else {
    sem_wait(&mutex);
    sem_wait(&full);
    v = get();
    sem_post(&empty);
    sem_post(&mutex);
  }
  return v;
}

static void *producer(void *arg) {
  (void)arg;
  for (int i = 1; i <= ITEMS; i++) produce(i);
  for (int i = 0; i < CONSUMERS; i++) produce(-1);
  return NULL;
}

static void *consumer(void *arg) {
  long *sum = arg;
  for (;;) {
    int v = consume();
    if (v == -1) break;
    *sum += v;
  }
  return NULL;
}

int main(int argc, char *argv[]) {
  outside = argc > 1 && strcmp(argv[1], "outside") == 0;
  sem_init(&empty, 0, SLOTS); /* every slot is free */
  sem_init(&full, 0, 0);      /* no items yet */
  sem_init(&mutex, 0, 1);     /* 1: works as a lock */

  pthread_t p, c[CONSUMERS];
  long sums[CONSUMERS] = {0};
  pthread_create(&p, NULL, producer, NULL);
  for (int i = 0; i < CONSUMERS; i++) pthread_create(&c[i], NULL, consumer, &sums[i]);
  pthread_join(p, NULL);
  long total = 0;
  for (int i = 0; i < CONSUMERS; i++) {
    pthread_join(c[i], NULL);
    total += sums[i];
  }
  printf("%s: consumers got %ld (want %ld)\n", outside ? "outside" : "inside", total,
         (long)ITEMS * (ITEMS + 1) / 2);
  return 0;
}
