/* blurtime: time blur_columns against your blur on the same picture.
 *
 *   ./blurtime big.rgb 3000 2000
 *
 * Each blur runs RUNS times, and the fastest run is printed, so one run that
 * the system interrupted does not decide the result. Then it checks that the
 * two pictures are the same, and writes yours to blurred.rgb. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "filter.h"
#include "image.h"
#include "seconds.h"

#define RUNS 5
#define SCALE 320 /* 1.25 in 1/256ths: 25% brighter */

typedef void (*blur_fn)(const Image *, Image *, fix);

static double best_time(blur_fn f, const Image *in, Image *out) {
  double best = 1e30;
  for (int r = 0; r < RUNS; r++) {
    double t0 = seconds();
    f(in, out, SCALE);
    double t = seconds() - t0;
    if (t < best) best = t;
  }
  return best;
}

int main(int argc, char *argv[]) {
  if (argc != 4) {
    fprintf(stderr, "usage: %s in.rgb width height\n", argv[0]);
    return 2;
  }
  int w = atoi(argv[2]);
  int h = atoi(argv[3]);
  if (w < 3 || h < 3) {
    fprintf(stderr, "%s: the picture must be at least 3 x 3\n", argv[0]);
    return 2;
  }
  Image *in = image_load(argv[1], w, h);
  Image *a = image_new(w, h);
  Image *b = image_new(w, h);
  if (in == NULL || a == NULL || b == NULL) return 1;

  printf("picture %d x %d, scale 1.25, best of %d runs\n", w, h, RUNS);
  double tc = best_time(blur_columns, in, a);
  printf("blur_columns  %.4f s\n", tc);
  double tb = best_time(blur, in, b);
  printf("blur          %.4f s\n", tb);
  printf("speed-up %.2f\n", tc / tb);

  int same = memcmp(a->rgb, b->rgb, image_bytes(w, h)) == 0;
  printf(same ? "same picture\n" : "DIFFERENT pictures: blur does not do what blur_columns does\n");
  int rc = same && image_save(b, "blurred.rgb") == 0 ? 0 : 1;
  if (rc == 0) printf("wrote blurred.rgb\n");
  image_free(in);
  image_free(a);
  image_free(b);
  return rc;
}
