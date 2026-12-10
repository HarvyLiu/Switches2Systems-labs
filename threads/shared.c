/* shared.c: the experiment of samevar.c (the address-spaces lab), with a
 * thread instead of a child process. The thread stores 200 in the global
 * value and prints its address and value. main waits for the thread to
 * end, then prints its own. */
#include <pthread.h>
#include <stdio.h>

int value = 100; /* a global: it lives in the data section */

static void *worker(void *arg) {
  (void)arg; /* this thread needs no argument */
  value = 200;
  printf("thread: &value = %p, value = %d\n", (void *)&value, value);
  return NULL;
}

int main(void) {
  pthread_t t;
  if (pthread_create(&t, NULL, worker, NULL) != 0) {
    fprintf(stderr, "pthread_create failed\n");
    return 1;
  }
  pthread_join(t, NULL); /* let the thread finish first */
  printf("main:   &value = %p, value = %d\n", (void *)&value, value);
  return 0;
}
