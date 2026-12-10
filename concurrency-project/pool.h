/* pool.h: worker threads that take tiles from a queue and filter them. */
#ifndef POOL_H
#define POOL_H

#include "filter.h"
#include "image.h"
#include "queue.h"

/* What all the workers share. They only read in, tiles and filter. Each
 * worker writes only the tiles of out that it takes. queue is the one thing
 * they change together, and its lock guards it. */
typedef struct {
  const Image *in;
  Image *out;
  const Tile *tiles;
  int ntiles;
  TileFilter filter;  /* what to do to one tile */
  Queue queue;        /* the numbers of the tiles that wait for a worker */
} Job;

/* One worker's own record. Nobody else writes it, so it needs no lock:
 * main reads it only after pthread_join. */
typedef struct {
  Job *job;
  int *done;  /* the tile numbers this worker did, room for ntiles */
  int ndone;  /* how many it did */
} Worker;

/* The body of a worker thread. arg points to its Worker. Take a tile
 * number; until it is -1, run job->filter on that tile and add the number
 * to done. Returns NULL. */
void *worker_main(void *arg);

/* Run job with nworkers threads (1 to 64) and a queue of qcap slots. When
 * it returns, every worker has been joined, and count[t] says how many
 * times tile t was done, counted from the workers' done lists.
 * Returns 0, or -1 if something could not be made. */
int run_pool(Job *job, int nworkers, int qcap, int *count);

#endif
