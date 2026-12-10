/* spin.c: N threads, each doing the work of spin.c in the processes lab:
 * three billion additions, waiting for nothing. Time it with the shell:
 *
 *   time ./spin 1     one thread
 *   time ./spin 2     two threads (the default)
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_THREADS 8

static void *spin(void *arg) {
  (void)arg;
  volatile unsigned long sum = 0; /* volatile: really do every addition */
  for (unsigned long i = 0; i < 3000000000UL; i++) sum = sum + i;
  return NULL;
}

int main(int argc, char *argv[]) {
  int n = argc > 1 ? atoi(argv[1]) : 2;
  if (n < 1 || n > MAX_THREADS) {
    fprintf(stderr, "usage: %s [threads, 1 to %d]\n", argv[0], MAX_THREADS);
    return 1;
  }
  pthread_t t[MAX_THREADS];
  for (int i = 0; i < n; i++) pthread_create(&t[i], NULL, spin, NULL);
  for (int i = 0; i < n; i++) pthread_join(t[i], NULL);
  return 0;
}
