/*
 * lock.c: three locks for count.c. The flag lock is given, and it is broken
 * on purpose. You write the other two (the chapter's lab section).
 */
#include <pthread.h>
#include "lock.h"

/* --- The flag lock: OSTEP's Figure 28.1. Two threads can both see 0. --- */
static volatile int flag = 0;

void flag_lock(void) {
  while (flag == 1)
    ;
  flag = 1;
}

void flag_unlock(void) {
  flag = 0;
}

/* --- A pthread mutex. --- */
pthread_mutex_t count_mutex = PTHREAD_MUTEX_INITIALIZER;

void mutex_lock(void) {
  /* TODO (checkpoint 2): lock count_mutex. */
}

void mutex_unlock(void) {
  /* TODO (checkpoint 2): unlock count_mutex. */
}

/* --- A spinlock, as xv6 builds one. 0 = free, 1 = held. --- */
int spin_locked = 0;

void spin_lock(void) {
  /* TODO (checkpoint 3): swap 1 into spin_locked with __atomic_exchange_n
     and __ATOMIC_ACQUIRE, until the old value was 0. */
}

void spin_unlock(void) {
  /* TODO (checkpoint 3): store 0 with __atomic_store_n and __ATOMIC_RELEASE. */
}
