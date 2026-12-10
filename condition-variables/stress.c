/*
 * stress.c: hammer the bounded queue (bq.c) from many threads.
 *
 *   ./stress one        one thread puts 1 to 5, then gets 5 and prints them
 *   ./stress P C N      P producer threads each put N items, C consumer
 *                       threads take them; then main checks that every
 *                       item came out exactly once, and that each consumer
 *                       saw each producer's items in the order they went in
 *
 * Producer p puts p*N, p*N + 1, ..., p*N + N - 1. After every producer has
 * finished, main puts one -1 for each consumer, and a consumer stops when it
 * gets -1. Exit status 0 if everything checks out, 1 if not. A bug that
 * bq.c catches itself (BUG: ...) exits with 3.
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bq.h"

#define MAXT 16

static struct bq q;
static int P, C, N;
static unsigned char *seen;    /* seen[v]: how many times v came out */
static long out_of_order;      /* added up by main after the joins */

struct consumer_arg {
  long got, bad_order, bad_value;
  int last[MAXT];              /* the last item this consumer got from each producer */
};

static void *producer(void *arg) {
  int p = (int)(long)arg;
  for (int i = 0; i < N; i++)
    bq_put(&q, p * N + i);
  return NULL;
}

static void *consumer(void *arg) {
  struct consumer_arg *a = arg;
  for (int p = 0; p < MAXT; p++) a->last[p] = -1;
  for (;;) {
    int v = bq_get(&q);
    if (v == -1) break;
    if (v < 0 || v >= P * N) { a->bad_value++; continue; }
    int p = v / N;
    if (v <= a->last[p]) a->bad_order++;
    a->last[p] = v;
    /* Each consumer writes only the items it got, so a correct queue never
     * lets two consumers write the same byte. */
    if (seen[v] < 255) seen[v]++;
    a->got++;
  }
  return NULL;
}

int main(int argc, char *argv[]) {
  bq_init(&q);
  if (argc == 2 && !strcmp(argv[1], "one")) {
    for (int i = 1; i <= 5; i++) bq_put(&q, i);
    for (int i = 1; i <= 5; i++) printf("%d%c", bq_get(&q), i < 5 ? ' ' : '\n');
    bq_destroy(&q);
    return 0;
  }
  if (argc != 4) {
    fprintf(stderr, "usage: %s one | %s producers consumers items\n", argv[0], argv[0]);
    return 2;
  }
  P = atoi(argv[1]);
  C = atoi(argv[2]);
  N = atoi(argv[3]);
  if (P < 1 || P > MAXT || C < 1 || C > MAXT || N < 1 || (long)P * N > 10000000) {
    fprintf(stderr, "%s: 1 to %d producers and consumers, at most 10000000 items in all\n", argv[0], MAXT);
    return 2;
  }
  seen = calloc((size_t)P * N, 1);
  if (!seen) { perror("calloc"); return 2; }

  pthread_t pt[MAXT], ct[MAXT];
  struct consumer_arg ca[MAXT];
  memset(ca, 0, sizeof ca);
  for (int i = 0; i < C; i++) pthread_create(&ct[i], NULL, consumer, &ca[i]);
  for (int i = 0; i < P; i++) pthread_create(&pt[i], NULL, producer, (void *)(long)i);
  for (int i = 0; i < P; i++) pthread_join(pt[i], NULL);
  for (int i = 0; i < C; i++) bq_put(&q, -1);        /* one stop sign each */
  long got = 0, bad_value = 0;
  for (int i = 0; i < C; i++) {
    pthread_join(ct[i], NULL);
    got += ca[i].got;
    out_of_order += ca[i].bad_order;
    bad_value += ca[i].bad_value;
  }

  long lost = 0, twice = 0;
  for (long v = 0; v < (long)P * N; v++) {
    if (seen[v] == 0) lost++;
    else if (seen[v] > 1) twice++;
  }
  printf("%d producers, %d consumers, %ld items in, %ld out: ", P, C, (long)P * N, got);
  if (!lost && !twice && !out_of_order && !bad_value) {
    printf("none lost, none twice, in order\n");
  } else {
    printf("%ld lost, %ld twice, %ld out of order, %ld not put by anyone\n", lost, twice, out_of_order, bad_value);
  }
  free(seen);
  bq_destroy(&q);
  return (lost || twice || out_of_order || bad_value) ? 1 : 0;
}
