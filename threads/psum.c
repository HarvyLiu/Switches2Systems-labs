/* psum.c: the lab. Write sum_part and parallel_sum (see psum.h). */
#include "psum.h"

#include <pthread.h>

void *sum_part(void *arg) {
  /* TODO 1: arg is a void *. Turn it into a struct part *, add up
   * a[lo] to a[hi - 1] into a long, and store the total in the part's sum.
   * Return NULL: the total travels in the struct, not in the return value. */
  (void)arg;
  return NULL;
}

long parallel_sum(const int *a, size_t n, int nthreads) {
  /* TODO 2:
   *   - return -1 if nthreads is less than 1 or more than PSUM_MAX_THREADS;
   *   - fill in one struct part per thread (an array of PSUM_MAX_THREADS of
   *     them is enough), with lo and hi as psum.h says;
   *   - start every thread with pthread_create(&t[i], NULL, sum_part,
   *     &parts[i]). It returns 0 when the thread started. If one fails,
   *     join the threads already started, then return -1;
   *   - only then join them all, and add up their sums. */
  (void)a;
  (void)n;
  (void)nthreads;
  return -1;
}
