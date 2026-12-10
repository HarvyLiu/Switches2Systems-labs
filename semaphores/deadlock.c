/* deadlock.c: two threads take two locks in opposite orders (OSTEP Fig 32.6).
 *
 *   ./deadlock           one takes a then b; two takes b then a
 *   ./deadlock ordered   both take a first, then b
 *
 * The short sleep holds the first lock long enough that, without the order
 * rule, each thread gets its first lock before the other asks for it. */
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static pthread_mutex_t a = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t b = PTHREAD_MUTEX_INITIALIZER;
static int ordered;

static void pause_a_moment(void) {
  struct timespec t = {0, 100 * 1000 * 1000}; /* 0.1 s */
  nanosleep(&t, NULL);
}

static void *one(void *arg) {
  (void)arg;
  pthread_mutex_lock(&a);
  pause_a_moment();
  pthread_mutex_lock(&b);
  pthread_mutex_unlock(&b);
  pthread_mutex_unlock(&a);
  return NULL;
}

static void *two(void *arg) {
  (void)arg;
  pthread_mutex_t *first = ordered ? &a : &b;
  pthread_mutex_t *second = ordered ? &b : &a;
  pthread_mutex_lock(first);
  pause_a_moment();
  pthread_mutex_lock(second);
  pthread_mutex_unlock(second);
  pthread_mutex_unlock(first);
  return NULL;
}

int main(int argc, char *argv[]) {
  ordered = argc > 1 && strcmp(argv[1], "ordered") == 0;
  pthread_t t1, t2;
  pthread_create(&t1, NULL, one, NULL);
  pthread_create(&t2, NULL, two, NULL);
  pthread_join(t1, NULL);
  pthread_join(t2, NULL);
  puts("main: both threads finished");
  return 0;
}
