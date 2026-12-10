/* tiles.c: the stress test (finished). It filters the cache project's
 * picture with worker threads, round after round, and checks every round
 * with your check_round.
 *
 *   ./tiles [-invert] width height tile workers rounds
 *
 * The queue has 8 slots. The one-thread answer is made once, before the
 * first round, with filter_all. A round stops the program at the first
 * problem that check_round reports (exit 1). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "filter.h"
#include "pattern.h"
#include "pool.h"

#define QCAP 8

int main(int argc, char *argv[]) {
  TileFilter f = blur_tile;
  const char *name = "blur";
  if (argc > 1 && strcmp(argv[1], "-invert") == 0) {
    f = invert_tile;
    name = "invert";
    argc--;
    argv++;
  }
  if (argc != 6) {
    fprintf(stderr, "usage: tiles [-invert] width height tile workers rounds\n");
    return 2;
  }
  int w = atoi(argv[1]), h = atoi(argv[2]), size = atoi(argv[3]);
  int nworkers = atoi(argv[4]), rounds = atoi(argv[5]);
  if (w < 3 || h < 3 || size < 1 || nworkers < 1 || nworkers > 64 || rounds < 1) {
    fprintf(stderr, "tiles: width and height at least 3, tile at least 1, 1 to 64 workers, rounds at least 1\n");
    return 2;
  }
  Image *in = image_pattern(w, h), *ref = image_new(w, h), *out = image_new(w, h);
  int ntiles;
  Tile *tiles = make_tiles(w, h, size, &ntiles);
  int *count = malloc(sizeof *count * (size_t)ntiles);
  if (!in || !ref || !out || !tiles || !count) {
    fprintf(stderr, "tiles: out of memory\n");
    return 2;
  }
  filter_all(f, in, ref, tiles, ntiles);

  int bad = 0;
  for (int r = 1; r <= rounds && !bad; r++) {
    memset(out->rgb, 0, image_bytes(w, h));
    Job job = {.in = in, .out = out, .tiles = tiles, .ntiles = ntiles, .filter = f};
    if (run_pool(&job, nworkers, QCAP, count) != 0) {
      printf("FAIL  round %d: run_pool returned -1\n", r);
      bad = 1;
    } else {
      bad = check_round(r, count, ntiles, out, ref);
    }
  }
  if (!bad)
    printf("PASS  %s, %d rounds, %d tiles, %d workers: every tile done once, picture right\n",
           name, rounds, ntiles, nworkers);
  free(count);
  free(tiles);
  image_free(out);
  image_free(ref);
  image_free(in);
  return bad;
}
