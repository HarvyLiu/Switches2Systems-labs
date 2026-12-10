/*
 * count.c: two threads each add 1 to one shared counter, n times, and every
 * add sits between lock() and unlock(). Which lock is used is the first
 * argument:
 *
 *   ./count none  N    no lock at all (the races chapter's counter)
 *   ./count flag  N    a plain flag, OSTEP's Figure 28.1 (it does not work)
 *   ./count mutex N    pthread_mutex_lock and pthread_mutex_unlock
 *   ./count spin  N    a spinlock with an atomic exchange, as in xv6
 *
 * The locks themselves are in lock.c. This file stays as it is.
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lock.h"

static volatile long counter = 0; /* volatile: see the races chapter */
static long n;
static void (*lock)(void);
static void (*unlock)(void);
static pthread_barrier_t start; /* so both loops begin at the same moment */

static void nothing(void) {}

static void *worker(void *arg) {
  (void)arg;
  pthread_barrier_wait(&start);
  for (long i = 0; i < n; i++) {
    lock();
    counter++;
    unlock();
  }
  return NULL;
}

int main(int argc, char **argv) {
  static const struct {
    const char *name;
    void (*lock)(void);
    void (*unlock)(void);
  } modes[] = {
    {"none", nothing, nothing},
    {"flag", flag_lock, flag_unlock},
    {"mutex", mutex_lock, mutex_unlock},
    {"spin", spin_lock, spin_unlock},
  };
  if (argc != 3) {
    fprintf(stderr, "usage: %s none|flag|mutex|spin N\n", argv[0]);
    return 2;
  }
  for (size_t i = 0; i < sizeof modes / sizeof modes[0]; i++) {
    if (strcmp(argv[1], modes[i].name) == 0) {
      lock = modes[i].lock;
      unlock = modes[i].unlock;
    }
  }
  n = atol(argv[2]);
  if (!lock || n <= 0) {
    fprintf(stderr, "usage: %s none|flag|mutex|spin N\n", argv[0]);
    return 2;
  }
  pthread_barrier_init(&start, NULL, 2);
  pthread_t a, b;
  if (pthread_create(&a, NULL, worker, NULL) != 0 || pthread_create(&b, NULL, worker, NULL) != 0) {
    fprintf(stderr, "pthread_create failed\n");
    return 1;
  }
  pthread_join(a, NULL);
  pthread_join(b, NULL);
  printf("%s: counter = %ld (expected %ld)\n", argv[1], counter, 2 * n);
  return 0;
}
