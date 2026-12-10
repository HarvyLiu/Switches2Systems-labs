/* test_queue.c: the checks of checkpoint 1 (the queue). Each check is its
 * own run, so tests/run.sh can give each one a time limit:
 *   ./test_queue NAME     prints one PASS or FAIL line; exit 0 if PASS */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../queue.h"

static void pause_ms(int ms) {
  struct timespec ts = {ms / 1000, (long)(ms % 1000) * 1000000L};
  nanosleep(&ts, NULL);
}

static int pass(const char *what) { printf("PASS  %s\n", what); return 0; }
static int fail(const char *what, const char *why) { printf("FAIL  %s: %s\n", what, why); return 1; }

/* A thread that takes tiles and records them; the test reads its record
 * only under rec_lock, or after pthread_join. */
static pthread_mutex_t rec_lock = PTHREAD_MUTEX_INITIALIZER;
typedef struct { Queue *q; int got; int returned; int *all; int nall; int max; } Taker;

static void *take_one(void *arg) {
  Taker *t = arg;
  int v = queue_take(t->q);
  pthread_mutex_lock(&rec_lock);
  t->got = v;
  t->returned = 1;
  pthread_mutex_unlock(&rec_lock);
  return NULL;
}

static void *take_all(void *arg) {
  Taker *t = arg;
  for (int v; (v = queue_take(t->q)) != -1;)
    if (t->nall < t->max) t->all[t->nall++] = v;
  return NULL;
}

static int returned(Taker *t) {
  pthread_mutex_lock(&rec_lock);
  int r = t->returned;
  pthread_mutex_unlock(&rec_lock);
  return r;
}

static int fifo(void) {
  const char *what = "put 1, 2, 3, then take three times: 1, 2, 3 (first in, first out)";
  Queue q;
  queue_init(&q, 4);
  queue_put(&q, 1); queue_put(&q, 2); queue_put(&q, 3);
  int a = queue_take(&q), b = queue_take(&q), c = queue_take(&q);
  queue_destroy(&q);
  if (a == 1 && b == 2 && c == 3) return pass(what);
  char why[80];
  snprintf(why, sizeof why, "got %d %d %d, want 1 2 3", a, b, c);
  return fail(what, why);
}

static int wrap(void) {
  const char *what = "a queue of 2 slots wraps around: 10 puts and takes in turn";
  Queue q;
  queue_init(&q, 2);
  for (int i = 0; i < 10; i += 2) {
    queue_put(&q, i); queue_put(&q, i + 1);
    int a = queue_take(&q), b = queue_take(&q);
    if (a != i || b != i + 1) {
      char why[80];
      snprintf(why, sizeof why, "after put %d and %d, the takes gave %d and %d", i, i + 1, a, b);
      queue_destroy(&q);
      return fail(what, why);
    }
  }
  queue_destroy(&q);
  return pass(what);
}

static int closed(void) {
  const char *what = "put 5 and 6, close: the takes give 5, 6, then -1, and -1 again";
  Queue q;
  queue_init(&q, 4);
  queue_put(&q, 5); queue_put(&q, 6);
  queue_close(&q);
  int a = queue_take(&q), b = queue_take(&q), c = queue_take(&q), d = queue_take(&q);
  queue_destroy(&q);
  if (a == 5 && b == 6 && c == -1 && d == -1) return pass(what);
  char why[80];
  snprintf(why, sizeof why, "got %d %d %d %d, want 5 6 -1 -1", a, b, c, d);
  return fail(what, why);
}

static int take_waits(void) {
  const char *what = "a take on an empty queue waits, and gets the tile put 0.2 s later";
  Queue q;
  queue_init(&q, 4);
  Taker t = {.q = &q};
  pthread_t th;
  pthread_create(&th, NULL, take_one, &t);
  pause_ms(200);
  if (returned(&t)) {
    char why[80];
    snprintf(why, sizeof why, "queue_take returned %d at once, on an empty queue", t.got);
    pthread_join(th, NULL);
    queue_destroy(&q);
    return fail(what, why);
  }
  queue_put(&q, 7);
  pthread_join(th, NULL);
  queue_destroy(&q);
  if (t.got == 7) return pass(what);
  char why[80];
  snprintf(why, sizeof why, "the waiting take got %d, want 7", t.got);
  return fail(what, why);
}

static void *put_two(void *arg) {
  Queue *q = arg;
  queue_put(q, 2); /* the queue holds 1 already, and has 1 slot */
  return NULL;
}

static int put_waits(void) {
  const char *what = "a put on a full queue waits until a take makes room";
  Queue q;
  queue_init(&q, 1);
  queue_put(&q, 1);
  pthread_t th;
  pthread_create(&th, NULL, put_two, &q);
  pause_ms(200);
  pthread_mutex_lock(&q.lock);
  int n = q.count;
  pthread_mutex_unlock(&q.lock);
  if (n != 1) {
    char why[80];
    snprintf(why, sizeof why, "count is %d with 1 slot: the put did not wait", n);
    queue_take(&q);
    queue_take(&q);
    pthread_join(th, NULL);
    queue_destroy(&q);
    return fail(what, why);
  }
  int a = queue_take(&q);
  pthread_join(th, NULL); /* the put can finish now */
  int b = queue_take(&q);
  queue_destroy(&q);
  if (a == 1 && b == 2) return pass(what);
  char why[80];
  snprintf(why, sizeof why, "the takes gave %d and %d, want 1 and 2", a, b);
  return fail(what, why);
}

static int close_wakes(void) {
  const char *what = "close wakes all 3 takes that wait on an empty queue, and each gets -1";
  Queue q;
  queue_init(&q, 4);
  Taker t[3] = {{.q = &q}, {.q = &q}, {.q = &q}};
  pthread_t th[3];
  for (int i = 0; i < 3; i++) pthread_create(&th[i], NULL, take_one, &t[i]);
  pause_ms(200);
  for (int i = 0; i < 3; i++)
    if (returned(&t[i])) {
      queue_close(&q);
      for (int k = 0; k < 3; k++) pthread_join(th[k], NULL);
      queue_destroy(&q);
      return fail(what, "a take returned before close, on an empty queue");
    }
  queue_close(&q);
  for (int i = 0; i < 3; i++) pthread_join(th[i], NULL);
  queue_destroy(&q);
  for (int i = 0; i < 3; i++)
    if (t[i].got != -1) return fail(what, "a woken take did not return -1");
  return pass(what);
}

static int many(void) {
  const char *what = "4 threads take 20000 numbers through 4 slots: each number once";
  enum { N = 20000, T = 4 };
  Queue q;
  queue_init(&q, 4);
  Taker t[T];
  pthread_t th[T];
  for (int i = 0; i < T; i++) {
    t[i] = (Taker){.q = &q, .all = malloc(sizeof(int) * N), .max = N};
    pthread_create(&th[i], NULL, take_all, &t[i]);
  }
  for (int v = 0; v < N; v++) queue_put(&q, v);
  queue_close(&q);
  int *seen = calloc(N, sizeof *seen);
  int bad = 0;
  char why[100] = "";
  for (int i = 0; i < T; i++) {
    pthread_join(th[i], NULL);
    for (int k = 0; k < t[i].nall; k++) {
      int v = t[i].all[k];
      if (v < 0 || v >= N) { if (!bad) snprintf(why, sizeof why, "a take gave %d, which was never put", v); bad = 1; }
      else seen[v]++;
    }
    free(t[i].all);
  }
  for (int v = 0; v < N && !bad; v++)
    if (seen[v] != 1) { snprintf(why, sizeof why, "number %d was taken %d times", v, seen[v]); bad = 1; }
  free(seen);
  queue_destroy(&q);
  return bad ? fail(what, why) : pass(what);
}

int main(int argc, char *argv[]) {
  static const struct { const char *name; int (*run)(void); } checks[] = {
    {"fifo", fifo}, {"wrap", wrap}, {"closed", closed}, {"take-waits", take_waits},
    {"put-waits", put_waits}, {"close-wakes", close_wakes}, {"many", many},
  };
  for (size_t i = 0; i < sizeof checks / sizeof checks[0]; i++)
    if (argc == 2 && strcmp(argv[1], checks[i].name) == 0) return checks[i].run();
  fprintf(stderr, "usage: test_queue fifo|wrap|closed|take-waits|put-waits|close-wakes|many\n");
  return 2;
}
