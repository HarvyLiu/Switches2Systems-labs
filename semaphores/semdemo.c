/* semdemo.c: a semaphore is a counter that threads can wait on.
 *
 *   ./semdemo
 *
 * main makes a semaphore with the value 2 and calls sem_wait three times.
 * The first two calls go straight through. The third finds the value 0 and
 * waits, until a helper thread calls sem_post one second later. */
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <time.h>

static sem_t s;

static void show(const char *what) {
  int v;
  sem_getvalue(&s, &v);
  printf("%-28s value %d\n", what, v);
  fflush(stdout);
}

static void *helper(void *arg) {
  (void)arg;
  struct timespec t = {1, 0}; /* 1 second */
  nanosleep(&t, NULL);
  puts("helper: sem_post");
  fflush(stdout);
  sem_post(&s);
  return NULL;
}

int main(void) {
  sem_init(&s, 0, 2); /* 0: shared by the threads of this process */
  show("sem_init(&s, 0, 2)");
  sem_wait(&s);
  show("sem_wait");
  sem_wait(&s);
  show("sem_wait");

  pthread_t t;
  pthread_create(&t, NULL, helper, NULL);
  puts("main: sem_wait again...");
  fflush(stdout);
  sem_wait(&s); /* waits here until the helper posts */
  show("main: past sem_wait");

  pthread_join(t, NULL);
  sem_destroy(&s);
  return 0;
}
