/* test.c: the tests for sbuf.c and bank.c. test.sh runs one test per run,
 * each under a time limit:
 *
 *   ./test_san order                  put 1 2 3, get them back in order
 *   ./test_san waits-empty            sbuf_get on an empty buffer must wait
 *   ./test_san waits-full             sbuf_put into a full buffer must wait
 *   ./test_san stress P C N SLOTS     P producers put N items each, C
 *                                     consumers take them: each item once
 *   ./test_san bank-opposite N        two threads move money 0->1 and 1->0
 *   ./test_san bank-many T N          T threads move money among 5 accounts
 *
 * Each run prints "ok" and exits 0, or prints one line that says what went
 * wrong and exits 1. */
#include <pthread.h>
#include <stdatomic.h> /* atomic_int: threads may share it with no data race */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "bank.h"
#include "sbuf.h"

static int failf(const char *msg, long a, long b) {
  printf(msg, a, b);
  putchar('\n');
  return 1;
}

/* nap: sleep for ms milliseconds (nanosleep takes seconds and nanoseconds) */
static void nap(long ms) {
  struct timespec t = {ms / 1000, (ms % 1000) * 1000000L};
  nanosleep(&t, NULL);
}

/* ------------------------------------------------------------ the buffer */
static sbuf_t sb;
static atomic_int returned; /* set by a helper thread when its call returns */
static int got;

static int test_order(void) {
  if (sbuf_init(&sb, 4) != 0) return failf("sbuf_init failed", 0, 0);
  for (int i = 1; i <= 3; i++) sbuf_put(&sb, i);
  for (int i = 1; i <= 3; i++) {
    int v = sbuf_get(&sb);
    if (v != i) return failf("get number %ld gave %ld", i, v);
  }
  sbuf_free(&sb);
  return 0;
}

static void *get_one(void *arg) {
  (void)arg;
  got = sbuf_get(&sb);
  atomic_store(&returned, 1);
  return NULL;
}

static int test_waits_empty(void) {
  if (sbuf_init(&sb, 4) != 0) return failf("sbuf_init failed", 0, 0);
  pthread_t t;
  pthread_create(&t, NULL, get_one, NULL);
  nap(200);
  if (atomic_load(&returned)) {
    pthread_join(t, NULL);
    return failf("sbuf_get on an empty buffer did not wait: it returned %ld", got, 0);
  }
  sbuf_put(&sb, 42);
  pthread_join(t, NULL);
  if (got != 42) return failf("got %ld, want 42", got, 0);
  sbuf_free(&sb);
  return 0;
}

static void *put_two(void *arg) {
  (void)arg;
  sbuf_put(&sb, 2);
  atomic_store(&returned, 1);
  return NULL;
}

static int test_waits_full(void) {
  if (sbuf_init(&sb, 1) != 0) return failf("sbuf_init failed", 0, 0);
  sbuf_put(&sb, 1); /* the only slot is now full */
  pthread_t t;
  pthread_create(&t, NULL, put_two, NULL);
  nap(200);
  if (atomic_load(&returned)) {
    pthread_join(t, NULL);
    return failf("sbuf_put into a full buffer did not wait", 0, 0);
  }
  int v = sbuf_get(&sb);
  pthread_join(t, NULL);
  if (v != 1) return failf("first get gave %ld, want 1", v, 0);
  v = sbuf_get(&sb);
  if (v != 2) return failf("second get gave %ld, want 2", v, 0);
  sbuf_free(&sb);
  return 0;
}

static int per_producer;
typedef struct { int first; } prod_arg;
typedef struct { unsigned char *seen; long total; } cons_arg; /* own array per consumer */

static void *producer(void *arg) {
  prod_arg *p = arg;
  for (int i = 0; i < per_producer; i++) sbuf_put(&sb, p->first + i);
  return NULL;
}

static void *consumer(void *arg) {
  cons_arg *c = arg;
  for (;;) {
    int v = sbuf_get(&sb);
    if (v == -1) break;
    if (v < 0 || v >= c->total) { c->seen[0] = 255; break; } /* not an item */
    if (c->seen[v] < 250) c->seen[v]++;
  }
  return NULL;
}

static int test_stress(int P, int C, int N, int slots) {
  if (P < 1 || P > 16 || C < 1 || C > 16 || N < 1 || slots < 1) return failf("bad arguments", 0, 0);
  if (sbuf_init(&sb, slots) != 0) return failf("sbuf_init failed", 0, 0);
  per_producer = N;
  long total = (long)P * N + 1; /* items are 1 .. P*N */
  pthread_t pt[16], ct[16];
  prod_arg pa[16];
  cons_arg ca[16];
  for (int i = 0; i < C; i++) {
    ca[i].seen = calloc((size_t)total, 1);
    ca[i].total = total;
    if (!ca[i].seen) return failf("calloc failed", 0, 0);
    pthread_create(&ct[i], NULL, consumer, &ca[i]);
  }
  for (int i = 0; i < P; i++) {
    pa[i].first = 1 + i * N;
    pthread_create(&pt[i], NULL, producer, &pa[i]);
  }
  for (int i = 0; i < P; i++) pthread_join(pt[i], NULL);
  for (int i = 0; i < C; i++) sbuf_put(&sb, -1); /* one stop sign each */
  for (int i = 0; i < C; i++) pthread_join(ct[i], NULL);
  long lost = 0, twice = 0, strange = 0;
  for (int i = 0; i < C; i++) strange += ca[i].seen[0];
  for (long v = 1; v < total; v++) {
    int n = 0;
    for (int i = 0; i < C; i++) n += ca[i].seen[v];
    if (n == 0) lost++;
    else if (n > 1) twice++;
  }
  int bad = 0;
  if (lost || twice || strange) {
    printf("%ld items lost, %ld taken more than once, %ld values no producer put\n", lost, twice, strange);
    bad = 1;
  }
  for (int i = 0; i < C; i++) free(ca[i].seen);
  sbuf_free(&sb);
  return bad;
}

/* -------------------------------------------------------------- the bank */
#define ACCOUNTS 5
static account_t acc[ACCOUNTS];
static int moves;

typedef struct { int from, to; unsigned seed; int random; } mover_arg;

static void *mover(void *arg) {
  mover_arg *m = arg;
  for (int i = 0; i < moves; i++) {
    if (m->random) {
      m->seed = m->seed * 1103515245u + 12345u; /* a small random-number step */
      int from = (int)((m->seed >> 16) % ACCOUNTS);
      m->seed = m->seed * 1103515245u + 12345u;
      int to = (int)((m->seed >> 16) % ACCOUNTS);
      transfer(acc, from, to, 1);
    } else {
      transfer(acc, m->from, m->to, 1);
    }
  }
  return NULL;
}

static int bank_total(void) {
  long sum = 0;
  for (int i = 0; i < ACCOUNTS; i++) sum += acc[i].balance;
  if (sum != ACCOUNTS * 1000L) return failf("the bank holds %ld in all, want %ld", sum, ACCOUNTS * 1000L);
  return 0;
}

static int test_bank_opposite(int n) {
  bank_init(acc, ACCOUNTS, 1000);
  moves = n;
  mover_arg m[2] = {{0, 1, 0, 0}, {1, 0, 0, 0}};
  pthread_t t[2];
  for (int i = 0; i < 2; i++) pthread_create(&t[i], NULL, mover, &m[i]);
  for (int i = 0; i < 2; i++) pthread_join(t[i], NULL);
  int bad = bank_total();
  if (!bad && (acc[0].balance != 1000 || acc[1].balance != 1000))
    bad = failf("accounts 0 and 1 hold %ld and %ld, want 1000 each", acc[0].balance, acc[1].balance);
  bank_free(acc, ACCOUNTS);
  return bad;
}

static int test_bank_many(int threads, int n) {
  if (threads < 1 || threads > 16) return failf("bad arguments", 0, 0);
  bank_init(acc, ACCOUNTS, 1000);
  moves = n;
  mover_arg m[16];
  pthread_t t[16];
  for (int i = 0; i < threads; i++) {
    m[i] = (mover_arg){0, 0, 7u + 31u * (unsigned)i, 1};
    pthread_create(&t[i], NULL, mover, &m[i]);
  }
  for (int i = 0; i < threads; i++) pthread_join(t[i], NULL);
  int bad = bank_total();
  bank_free(acc, ACCOUNTS);
  return bad;
}

int main(int argc, char *argv[]) {
  int bad;
  const char *t = argc > 1 ? argv[1] : "";
  if (!strcmp(t, "order")) bad = test_order();
  else if (!strcmp(t, "waits-empty")) bad = test_waits_empty();
  else if (!strcmp(t, "waits-full")) bad = test_waits_full();
  else if (!strcmp(t, "stress") && argc == 6) bad = test_stress(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
  else if (!strcmp(t, "bank-opposite") && argc == 3) bad = test_bank_opposite(atoi(argv[2]));
  else if (!strcmp(t, "bank-many") && argc == 4) bad = test_bank_many(atoi(argv[2]), atoi(argv[3]));
  else {
    fprintf(stderr, "usage: %s order|waits-empty|waits-full|stress P C N SLOTS|bank-opposite N|bank-many T N\n", argv[0]);
    return 2;
  }
  if (!bad) puts("ok");
  return bad;
}
