/* race.c: two threads each add 1 to one shared counter n times (the idea of
   OSTEP's Figure 26.6). Run it as ./race N; N is 10000000 if you leave it out.

   It prints "counter = TOTAL (expected 2N)" and always exits 0, even when the
   total is wrong: the wrong total is the point of the program.

   The counter is volatile, so the compiler keeps a load, an add and a store
   on every pass of the loop. Build with -DNO_VOLATILE (make race_nv) to drop
   the volatile and see what -O2 does to the loop then. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef NO_VOLATILE
static long counter = 0;
#else
static volatile long counter = 0;
#endif
static long n;

static void *worker(void *arg) {
  (void)arg;
  for (long i = 0; i < n; i++)
    counter = counter + 1;
  return NULL;
}

int main(int argc, char *argv[]) {
  n = argc > 1 ? atol(argv[1]) : 10000000;
  pthread_t a, b;
  if (pthread_create(&a, NULL, worker, NULL) != 0 || pthread_create(&b, NULL, worker, NULL) != 0) {
    fprintf(stderr, "race: pthread_create failed\n");
    return 1;
  }
  pthread_join(a, NULL);
  pthread_join(b, NULL);
  printf("counter = %ld (expected %ld)\n", (long)counter, 2 * n);
  return 0;
}
