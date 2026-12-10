/* filter.c: a blur with a brightness scale, and a quarter turn. */
#include "filter.h"

#include <string.h>

uint8_t scale_sum(int sum, fix scale) {
  /*
   * TODO 1. Return the average of the 9 bytes (sum / 9) times scale, as a
   * whole number, and never more than 255. Do it in integers, with ONE
   * division at the end: sum * scale / (9 * FIX_ONE). Dividing twice rounds
   * down twice. Example: sum 900 (nine bytes of 100) with scale 320 (1.25)
   * gives 125.
   */
  (void)sum;
  (void)scale;
  return 0;
}

/* The border pixels have no full 3 x 3 around them, so they are copied. */
static void copy_border(const Image *in, Image *out) {
  int w = in->width, h = in->height;
  for (int x = 0; x < w; x++) {
    memcpy(&out->rgb[((size_t)0 * w + x) * 3], &in->rgb[((size_t)0 * w + x) * 3], 3);
    memcpy(&out->rgb[((size_t)(h - 1) * w + x) * 3], &in->rgb[((size_t)(h - 1) * w + x) * 3], 3);
  }
  for (int y = 0; y < h; y++) {
    memcpy(&out->rgb[((size_t)y * w + 0) * 3], &in->rgb[((size_t)y * w + 0) * 3], 3);
    memcpy(&out->rgb[((size_t)y * w + w - 1) * 3], &in->rgb[((size_t)y * w + w - 1) * 3], 3);
  }
}

void blur_columns(const Image *in, Image *out, fix scale) {
  int h = in->height;
  size_t row = (size_t)in->width * 3; /* bytes in one row */
  copy_border(in, out);
  for (size_t i = 3; i < row - 3; i++) { /* byte i of a row outside ... */
    for (int y = 1; y < h - 1; y++) {   /* ... the rows inside: down a column */
      const uint8_t *up = &in->rgb[(size_t)(y - 1) * row]; /* the row above */
      const uint8_t *mid = up + row;                        /* this row */
      const uint8_t *down = mid + row;                      /* the row below */
      /* i - 3 and i + 3 are the same color in the pixels left and right */
      int sum = up[i - 3] + up[i] + up[i + 3]
              + mid[i - 3] + mid[i] + mid[i + 3]
              + down[i - 3] + down[i] + down[i + 3];
      out->rgb[(size_t)y * row + i] = scale_sum(sum, scale);
    }
  }
}

void blur(const Image *in, Image *out, fix scale) {
  /*
   * TODO 2. This is a copy of blur_columns. It works. Time it first
   * (make time-blur), then swap the two outer loops so that the reads walk
   * along the rows, and time it again.
   */
  int h = in->height;
  size_t row = (size_t)in->width * 3; /* bytes in one row */
  copy_border(in, out);
  for (size_t i = 3; i < row - 3; i++) { /* byte i of a row outside ... */
    for (int y = 1; y < h - 1; y++) {   /* ... the rows inside: down a column */
      const uint8_t *up = &in->rgb[(size_t)(y - 1) * row]; /* the row above */
      const uint8_t *mid = up + row;                        /* this row */
      const uint8_t *down = mid + row;                      /* the row below */
      /* i - 3 and i + 3 are the same color in the pixels left and right */
      int sum = up[i - 3] + up[i] + up[i + 3]
              + mid[i - 3] + mid[i] + mid[i + 3]
              + down[i - 3] + down[i] + down[i + 3];
      out->rgb[(size_t)y * row + i] = scale_sum(sum, scale);
    }
  }
}

void rotate(const Image *in, Image *out) {
  int w = in->width, h = in->height;
  /* Pixel (x, y) of in goes to pixel (h - 1 - y, x) of out, which is h wide. */
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++)
      memcpy(&out->rgb[((size_t)x * h + (h - 1 - y)) * 3], &in->rgb[((size_t)y * w + x) * 3], 3);
}

void rotate_blocked(const Image *in, Image *out, int b) {
  /*
   * TODO 3. Do what rotate does, one b x b tile of in at a time: two outer
   * loops pick the tile's corner (y0, x0), stepping by b, and two inner loops
   * walk the pixels inside the tile. The width and height need not be
   * multiples of b, so the last tiles in a row or a column are smaller: stop
   * each inner loop at the edge of the picture.
   */
  (void)in;
  (void)out;
  (void)b;
}
