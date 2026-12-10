/* test_pool.c: the checks of checkpoint 2 (the workers), one per run:
 *   ./test_pool NAME     prints one PASS or FAIL line; exit 0 if PASS
 * Each check runs run_pool once and compares with the one-thread answer.
 * It does not use your check_round: that is checkpoint 3. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../filter.h"
#include "../pattern.h"
#include "../pool.h"

static int run(const char *what, TileFilter f, int w, int h, int size, int nworkers, int qcap) {
  Image *in = image_pattern(w, h), *ref = image_new(w, h), *out = image_new(w, h);
  int ntiles;
  Tile *tiles = make_tiles(w, h, size, &ntiles);
  int *count = calloc((size_t)ntiles, sizeof *count);
  filter_all(f, in, ref, tiles, ntiles);
  Job job = {.in = in, .out = out, .tiles = tiles, .ntiles = ntiles, .filter = f};
  int r = run_pool(&job, nworkers, qcap, count);
  char why[100] = "";
  if (r != 0) snprintf(why, sizeof why, "run_pool returned %d", r);
  for (int t = 0; t < ntiles && !why[0]; t++)
    if (count[t] != 1) snprintf(why, sizeof why, "tile %d was done %d times (want 1)", t, count[t]);
  if (!why[0] && memcmp(out->rgb, ref->rgb, image_bytes(w, h)) != 0) {
    size_t i = 0;
    while (out->rgb[i] == ref->rgb[i]) i++;
    snprintf(why, sizeof why, "the picture differs, first at pixel (%d, %d)",
             (int)(i / 3 % (size_t)w), (int)(i / 3 / (size_t)w));
  }
  free(count);
  free(tiles);
  image_free(out);
  image_free(ref);
  image_free(in);
  if (why[0]) { printf("FAIL  %s: %s\n", what, why); return 1; }
  printf("PASS  %s\n", what);
  return 0;
}

int main(int argc, char *argv[]) {
  const char *n = argc == 2 ? argv[1] : "";
  if (strcmp(n, "one") == 0)
    return run("1 worker blurs 37 x 23 in 60 tiles of 4 x 4", blur_tile, 37, 23, 4, 1, 8);
  if (strcmp(n, "four") == 0)
    return run("4 workers blur 37 x 23: every tile once, the same picture", blur_tile, 37, 23, 4, 4, 8);
  if (strcmp(n, "invert") == 0)
    return run("4 workers invert 37 x 23: the filter comes through the pointer", invert_tile, 37, 23, 4, 4, 8);
  if (strcmp(n, "small-queue") == 0)
    return run("3 workers, a queue of 1 slot, 150 tiles of 2 x 2", blur_tile, 30, 20, 2, 3, 1);
  if (strcmp(n, "more-workers") == 0)
    return run("16 workers and only 4 tiles: the idle ones still end", blur_tile, 8, 5, 4, 16, 8);
  fprintf(stderr, "usage: test_pool one|four|invert|small-queue|more-workers\n");
  return 2;
}
