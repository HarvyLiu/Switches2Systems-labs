/* psum.h: add up an array with several threads.
 *
 * parallel_sum(a, n, nthreads) cuts a[0..n-1] into nthreads parts and starts
 * one thread per part. Thread i adds up a[lo] to a[hi - 1], where
 *
 *     lo = i * n / nthreads        hi = (i + 1) * n / nthreads
 *
 * and stores its total in its own struct part. When every thread has been
 * joined, parallel_sum adds the parts' totals and returns the sum.
 * It returns -1 if nthreads is less than 1 or more than PSUM_MAX_THREADS,
 * or if a thread cannot be created. */
#ifndef PSUM_H
#define PSUM_H

#include <stddef.h>

#define PSUM_MAX_THREADS 16

struct part {
  const int *a;  /* the whole array */
  size_t lo, hi; /* this thread adds a[lo] to a[hi - 1] */
  long sum;      /* and stores the total here */
};

/* The function every thread runs. arg points to that thread's struct part. */
void *sum_part(void *arg);

long parallel_sum(const int *a, size_t n, int nthreads);

#endif
