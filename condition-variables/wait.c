/*
 * wait.c: one thread waits until main says "done", in two ways.
 *
 *   ./wait spin   the waiter takes the lock, looks at done, lets go, and
 *                 looks again, over and over, until done is 1
 *   ./wait cond   the waiter sleeps on a condition variable until main
 *                 signals it
 *
 * main sleeps for 1 second, then sets done (holding the lock) and signals.
 * At the end, the program prints how many times the waiter looked at done.
 */
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t c = PTHREAD_COND_INITIALIZER;
static int done = 0;    /* shared: read and written only with m held */
static long looks = 0;  /* only the waiter changes it */
static int spin;

static void *waiter(void *arg) {
  (void)arg;
  pthread_mutex_lock(&m);
  if (spin) {
    while (!done) {                 /* look, let go, take it again, look */
      looks++;
      pthread_mutex_unlock(&m);
      pthread_mutex_lock(&m);
    }
  } else {
    while (!done) {                 /* look; if not yet, sleep */
      looks++;
      pthread_cond_wait(&c, &m);    /* lets go of m while it sleeps */
    }
  }
  pthread_mutex_unlock(&m);
  return NULL;
}

int main(int argc, char *argv[]) {
  if (argc != 2 || (strcmp(argv[1], "spin") && strcmp(argv[1], "cond"))) {
    fprintf(stderr, "usage: %s spin|cond\n", argv[0]);
    return 2;
  }
  spin = !strcmp(argv[1], "spin");
  pthread_t t;
  pthread_create(&t, NULL, waiter, NULL);
  sleep(1);
  pthread_mutex_lock(&m);
  done = 1;
  pthread_cond_signal(&c);
  pthread_mutex_unlock(&m);
  pthread_join(t, NULL);
  printf("%s: the waiter looked at done %ld times\n", argv[1], looks);
  return 0;
}
