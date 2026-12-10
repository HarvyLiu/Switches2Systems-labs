/* rottime: time rotate against your rotate_blocked on the same picture.
 *
 *   ./rottime big.rgb 3000 2000        tiles of 8 x 8 pixels
 *   ./rottime big.rgb 3000 2000 16     tiles of 16 x 16
 *
 * Each one runs RUNS times, and the fastest run is printed. Then it checks
 * that the two pictures are the same, and writes yours to rotated.rgb. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "filter.h"
#include "image.h"
#include "seconds.h"

#define RUNS 5

int main(int argc, char *argv[]) {
  if (argc != 4 && argc != 5) {
    fprintf(stderr, "usage: %s in.rgb width height [tile]\n", argv[0]);
    return 2;
  }
  int w = atoi(argv[2]);
  int h = atoi(argv[3]);
  int tile = argc == 5 ? atoi(argv[4]) : 8;
  if (w < 1 || h < 1 || tile < 1) {
    fprintf(stderr, "%s: width, height and tile must be 1 or more\n", argv[0]);
    return 2;
  }
  Image *in = image_load(argv[1], w, h);
  Image *a = image_new(h, w); /* a quarter turn swaps width and height */
  Image *b = image_new(h, w);
  if (in == NULL || a == NULL || b == NULL) return 1;

  printf("picture %d x %d, tile %d x %d, best of %d runs\n", w, h, tile, tile, RUNS);
  double tr = 1e30, tb = 1e30;
  for (int r = 0; r < RUNS; r++) {
    double t0 = seconds();
    rotate(in, a);
    double t = seconds() - t0;
    if (t < tr) tr = t;
  }
  printf("rotate          %.4f s\n", tr);
  for (int r = 0; r < RUNS; r++) {
    double t0 = seconds();
    rotate_blocked(in, b, tile);
    double t = seconds() - t0;
    if (t < tb) tb = t;
  }
  printf("rotate_blocked  %.4f s\n", tb);
  printf("speed-up %.2f\n", tr / tb);

  int same = memcmp(a->rgb, b->rgb, image_bytes(w, h)) == 0;
  printf(same ? "same picture\n" : "DIFFERENT pictures: rotate_blocked does not do what rotate does\n");
  int rc = same && image_save(b, "rotated.rgb") == 0 ? 0 : 1;
  if (rc == 0) printf("wrote rotated.rgb (%d x %d)\n", h, w);
  image_free(in);
  image_free(a);
  image_free(b);
  return rc;
}
