/* hello.c: main starts two threads in one process. Each prints
 * the address of the global shared, the address of its own local, and the
 * number of the CPU it is running on at that moment. Then main waits for
 * both with pthread_join.
 *
 * _GNU_SOURCE: sched_getcpu is not ISO C and not POSIX either. It is an
 * extension of the GNU C library, so <sched.h> declares it only when the
 * file asks for GNU extensions, before its first #include. It is the only
 * file in this lab that needs that. */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdio.h>

int shared = 0; /* a global: one for the whole process */

static void *worker(void *arg) {
  const char *name = arg; /* the void * that main passed in */
  int local = 0;
  for (volatile long i = 0; i < 50000000; i++) /* stay busy for a moment */
    ;
  printf("%s: &shared = %p  &local = %p  cpu %d\n", name, (void *)&shared,
         (void *)&local, sched_getcpu());
  return NULL;
}

int main(void) {
  pthread_t t1, t2;
  int local = 0;
  printf("main: &shared = %p  &local = %p  cpu %d\n", (void *)&shared,
         (void *)&local, sched_getcpu());
  pthread_create(&t1, NULL, worker, "thread 1");
  pthread_create(&t2, NULL, worker, "thread 2");
  pthread_join(t1, NULL); /* wait until thread 1 has returned */
  pthread_join(t2, NULL); /* and thread 2 */
  printf("main: both threads finished\n");
  return 0;
}
