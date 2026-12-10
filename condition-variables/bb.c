/*
 * bb.c: the bounded buffer of OSTEP Chapter 30, in three versions.
 *
 *   ./bb VERSION loops consumers slots
 *
 * VERSION  if1     one condition variable, and if   (OSTEP Fig 30.8, broken)
 *          while1  one condition variable, and while (Fig 30.10, broken)
 *          while2  two condition variables, and while (Figs 30.12-30.14)
 *
 * One producer puts 1, 2, ..., loops, then one -1 for each consumer. Each
 * consumer adds up what it gets and stops at -1. At the end, main prints
 * the total and the total it should be. A get() from an empty buffer is a
 * bug: it prints BUG and the program exits with status 3.
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXSLOTS 64
static int buffer[MAXSLOTS];
static int slots, fill_ptr, use_ptr, count;
static const char *version;

static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond = PTHREAD_COND_INITIALIZER;   /* if1 and while1 */
static pthread_cond_t empty = PTHREAD_COND_INITIALIZER;  /* while2: producers wait here */
static pthread_cond_t fill = PTHREAD_COND_INITIALIZER;   /* while2: consumers wait here */

static void put(int v) {
  if (count == slots) { fprintf(stderr, "BUG: put into a full buffer\n"); exit(3); }
  buffer[fill_ptr] = v;
  fill_ptr = (fill_ptr + 1) % slots;
  count++;
}

static int get(void) {
  if (count == 0) { fprintf(stderr, "BUG: get from an empty buffer\n"); exit(3); }
  int v = buffer[use_ptr];
  use_ptr = (use_ptr + 1) % slots;
  count--;
  return v;
}

static void produce(int v) {
  pthread_mutex_lock(&m);                                       /* p1 */
  if (!strcmp(version, "if1")) {
    if (count == slots) pthread_cond_wait(&cond, &m);           /* p2, p3 */
    put(v);                                                     /* p4 */
    pthread_cond_signal(&cond);                                 /* p5 */
  } else if (!strcmp(version, "while1")) {
    while (count == slots) pthread_cond_wait(&cond, &m);
    put(v);
    pthread_cond_signal(&cond);
  } else {
    while (count == slots) pthread_cond_wait(&empty, &m);
    put(v);
    pthread_cond_signal(&fill);
  }
  pthread_mutex_unlock(&m);                                     /* p6 */
}

static int consume(void) {
  int v;
  pthread_mutex_lock(&m);                                       /* c1 */
  if (!strcmp(version, "if1")) {
    if (count == 0) pthread_cond_wait(&cond, &m);               /* c2, c3 */
    v = get();                                                  /* c4 */
    pthread_cond_signal(&cond);                                 /* c5 */
  } else if (!strcmp(version, "while1")) {
    while (count == 0) pthread_cond_wait(&cond, &m);
    v = get();
    pthread_cond_signal(&cond);
  } else {
    while (count == 0) pthread_cond_wait(&fill, &m);
    v = get();
    pthread_cond_signal(&empty);
  }
  pthread_mutex_unlock(&m);                                     /* c6 */
  return v;
}

static int loops, consumers;

static void *producer(void *arg) {
  (void)arg;
  for (int i = 1; i <= loops; i++) produce(i);
  for (int i = 0; i < consumers; i++) produce(-1);
  return NULL;
}

static void *consumer(void *arg) {
  long *sum = arg;
  for (;;) {
    int v = consume();
    if (v == -1) break;
    *sum += v;
  }
  return NULL;
}

int main(int argc, char *argv[]) {
  if (argc != 5 || (strcmp(argv[1], "if1") && strcmp(argv[1], "while1") && strcmp(argv[1], "while2"))) {
    fprintf(stderr, "usage: %s if1|while1|while2 loops consumers slots\n", argv[0]);
    return 2;
  }
  version = argv[1];
  loops = atoi(argv[2]);
  consumers = atoi(argv[3]);
  slots = atoi(argv[4]);
  if (loops < 0 || consumers < 1 || consumers > 16 || slots < 1 || slots > MAXSLOTS) {
    fprintf(stderr, "%s: loops >= 0, 1 to 16 consumers, 1 to %d slots\n", argv[0], MAXSLOTS);
    return 2;
  }
  pthread_t p, c[16];
  long sums[16] = {0};
  pthread_create(&p, NULL, producer, NULL);
  for (int i = 0; i < consumers; i++) pthread_create(&c[i], NULL, consumer, &sums[i]);
  pthread_join(p, NULL);
  long total = 0;
  for (int i = 0; i < consumers; i++) {
    pthread_join(c[i], NULL);
    total += sums[i];
  }
  long want = (long)loops * (loops + 1) / 2;
  printf("%s: the consumers got %ld (want %ld)\n", version, total, want);
  return total == want ? 0 : 1;
}
