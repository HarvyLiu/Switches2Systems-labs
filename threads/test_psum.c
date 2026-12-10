/* test_psum.c: the tests for parallel_sum. make test builds them with
 * AddressSanitizer and UBSan, and runs them under a time limit.
 *
 * The Makefile links this file with -Wl,--wrap=pthread_create and
 * -Wl,--wrap=pthread_join. Then every call to pthread_create in psum.c goes
 * to __wrap_pthread_create below, which writes down what it was asked and
 * then calls the real pthread_create (__real_pthread_create). The same for
 * pthread_join. That is how the tests can see whether your parallel_sum
 * really starts threads, which function they run, and when it joins them. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psum.h"

/* ------------------------------------------------------------ the wrappers */
#define MAX_LOG 64
static char order[MAX_LOG + 1]; /* 'c' for each create, 'j' for each join */
static int creates, joins, bad_start;
static void *args[MAX_LOG];

int __real_pthread_create(pthread_t *t, const pthread_attr_t *attr,
                          void *(*start)(void *), void *arg);
int __real_pthread_join(pthread_t t, void **ret);

int __wrap_pthread_create(pthread_t *t, const pthread_attr_t *attr,
                          void *(*start)(void *), void *arg) {
  size_t k = strlen(order);
  if (k < MAX_LOG) order[k] = 'c';
  if (creates < MAX_LOG) args[creates] = arg;
  creates++;
  if (start != sum_part) bad_start++;
  return __real_pthread_create(t, attr, start, arg);
}

int __wrap_pthread_join(pthread_t t, void **ret) {
  size_t k = strlen(order);
  if (k < MAX_LOG) order[k] = 'j';
  joins++;
  return __real_pthread_join(t, ret);
}

static void reset(void) {
  memset(order, 0, sizeof order);
  creates = joins = bad_start = 0;
}

/* --------------------------------------------------------------- the tests */
static int passed, total;

static void pass(const char *name) {
  printf("PASS  %s\n", name);
  passed++;
  total++;
}

static void fail(const char *name, const char *why) {
  printf("FAIL  %s: %s\n", name, why);
  total++;
}

/* An array 1, 2, ..., n (n may be 0). */
static int *one_to(size_t n) {
  int *a = malloc((n ? n : 1) * sizeof *a);
  if (!a) {
    perror("malloc");
    exit(2);
  }
  for (size_t i = 0; i < n; i++) a[i] = (int)(i + 1);
  return a;
}

/* parallel_sum of 1, 2, ..., n must be n(n + 1)/2. */
static void sum_test(const char *name, size_t n, int nthreads) {
  int *a = one_to(n);
  long want = (long)n * (long)(n + 1) / 2;
  reset();
  long got = parallel_sum(a, n, nthreads);
  char why[160];
  if (got != want) {
    snprintf(why, sizeof why, "got %ld, want %ld", got, want);
    fail(name, why);
  } else {
    pass(name);
  }
  free(a);
}

static void bad_counts(void) {
  const char *name = "0 threads or too many is an error: -1";
  int a[3] = {1, 2, 3};
  char why[160];
  reset();
  long zero = parallel_sum(a, 3, 0);
  long many = parallel_sum(a, 3, PSUM_MAX_THREADS + 1);
  if (zero != -1 || many != -1) {
    snprintf(why, sizeof why, "0 threads gave %ld and %d threads gave %ld, want -1 for both",
             zero, PSUM_MAX_THREADS + 1, many);
    fail(name, why);
  } else if (creates != 0) {
    fail(name, "it returned -1, but it started threads first");
  } else {
    pass(name);
  }
}

/* What the wrappers saw during one call with 4 threads. */
static void thread_tests(void) {
  enum { N = 1000, T = 4 };
  int *a = one_to(N);
  char why[200];
  reset();
  (void)parallel_sum(a, N, T);

  if (creates != T) {
    snprintf(why, sizeof why, "pthread_create was called %d time(s), want %d", creates, T);
    fail("4 threads: creates 4 threads", why);
  } else {
    pass("4 threads: creates 4 threads");
  }

  if (creates == 0) {
    fail("every thread runs sum_part", "no thread was created");
  } else if (bad_start) {
    fail("every thread runs sum_part", "a thread was started with another function");
  } else {
    pass("every thread runs sum_part");
  }

  int same = 0;
  for (int i = 0; i < creates && i < MAX_LOG; i++)
    for (int k = 0; k < i; k++)
      if (args[i] == args[k]) same = 1;
  if (creates == 0) {
    fail("each thread gets its own struct part", "no thread was created");
  } else if (same) {
    fail("each thread gets its own struct part", "two threads got the same pointer as their argument");
  } else {
    pass("each thread gets its own struct part");
  }

  if (creates == 0 || joins != creates) {
    snprintf(why, sizeof why, "%d create(s) but %d join(s)", creates, joins);
    fail("joins every thread it started", why);
  } else {
    pass("joins every thread it started");
  }

  const char *firstj = strchr(order, 'j');
  const char *lastc = strrchr(order, 'c');
  if (creates == 0) {
    fail("starts all threads before the first join", "no thread was created");
  } else if (firstj && lastc && firstj < lastc) {
    snprintf(why, sizeof why,
             "the calls came in the order %s (c create, j join), so the threads never ran at the same time",
             order);
    fail("starts all threads before the first join", why);
  } else {
    pass("starts all threads before the first join");
  }
  free(a);
}

int main(void) {
  sum_test("1 thread: 1 + 2 + ... + 10", 10, 1);
  sum_test("2 threads: 1 + 2 + ... + 10", 10, 2);
  sum_test("4 threads: 1 + 2 + ... + 1001, parts of different sizes", 1001, 4);
  sum_test("8 threads, only 3 numbers: some parts are empty", 3, 8);
  sum_test("3 threads, no numbers at all", 0, 3);
  sum_test("2 threads, 2,000,000 numbers: the sum needs a long", 2000000, 2);
  bad_counts();
  thread_tests();
  printf("%d of %d passed\n", passed, total);
  return passed == total ? 0 : 1;
}
