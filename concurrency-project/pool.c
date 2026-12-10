/* pool.c: the workers. Checkpoint 2: write worker_main and run_pool. */
#include "pool.h"

#include <stdlib.h>
#include <string.h>

void *worker_main(void *arg) {
  Worker *me = arg;
  /* TODO (checkpoint 2): take tile numbers from me->job->queue until you
   * get -1. For each one, call the job's filter through its pointer on
   * that tile, then add the number to me->done. */
  (void)me;
  return NULL;
}

int run_pool(Job *job, int nworkers, int qcap, int *count) {
  /* TODO (checkpoint 2):
   * 1. queue_init(&job->queue, qcap).
   * 2. For each worker: a Worker with job, a done array of job->ntiles
   *    ints (malloc), ndone 0; then pthread_create with worker_main.
   * 3. Put every tile number, 0 to ntiles - 1, into the queue; then
   *    queue_close.
   * 4. pthread_join every worker. Only after its join, add its done list
   *    into count, and free it.
   * 5. queue_destroy, and return 0. */
  (void)job;
  (void)nworkers;
  (void)qcap;
  memset(count, 0, sizeof *count * (size_t)job->ntiles);
  return 0;
}
