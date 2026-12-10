/* split.c: the count of race.c, two threads with n each, but without a race.
   Run it as ./split N; N is 10000000 if you leave it out. It prints
   "total = TOTAL (expected 2N)".

   As given, it has the same race as race.c: both workers add to the global
   total. Your job (the chapter's lab, "The other way out: do not share"):

   1. In worker, count into this thread's own slot, s->count, and never touch
      total. (A local variable in the loop, stored into s->count at the end,
      is fine too.)
   2. In main, after both pthread_join calls, add the two slots' counts into
      total.

   Then nothing is written by two threads at once: each slot has one writer,
   and main reads the slots only after join has waited for both workers.
   make test checks the totals and runs ThreadSanitizer on ./split_tsan. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

/* One per thread: how many to count, and what this thread counted. */
struct slot {
  long n;
  long count;
};

static long total = 0;

static void *worker(void *arg) {
  struct slot *s = arg;
  /* TODO (step 1): this loop adds to the shared total, so two threads race.
     Count into s->count instead. */
  for (long i = 0; i < s->n; i++)
    total = total + 1;
  return NULL;
}

int main(int argc, char *argv[]) {
  long n = argc > 1 ? atol(argv[1]) : 10000000;
  struct slot sa = { n, 0 };
  struct slot sb = { n, 0 };
  pthread_t a, b;
  if (pthread_create(&a, NULL, worker, &sa) != 0 || pthread_create(&b, NULL, worker, &sb) != 0) {
    fprintf(stderr, "split: pthread_create failed\n");
    return 1;
  }
  pthread_join(a, NULL);
  pthread_join(b, NULL);
  /* TODO (step 2): both workers are done here. Add their counts into total. */
  printf("total = %ld (expected %ld)\n", total, 2 * n);
  return 0;
}
