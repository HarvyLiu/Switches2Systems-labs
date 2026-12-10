/* filter.h: the two picture operations of the cache project. */
#ifndef FILTER_H
#define FILTER_H

#include <stdint.h>

#include "image.h"

/* A fixed-point number in 1/256ths, as in the fractions chapter:
 * 256 means 1.0, and 320 means 1.25. */
typedef int32_t fix;
#define FIX_ONE 256

/*
 * One color byte of the blurred picture. sum is the sum of the 9 bytes of
 * one color (red, green or blue) around a pixel, 0 to 9 * 255. The result is
 * their average times scale (0 to 4 * FIX_ONE), rounded down, and at most 255.
 */
uint8_t scale_sum(int sum, fix scale);

/* The 3 x 3 blur with a brightness scale, written with x in the outer loop.
 * It is finished: keep it as it is, so you can time your own blur against it.
 * in and out have the same size, and are at least 3 x 3. */
void blur_columns(const Image *in, Image *out, fix scale);

/* The same blur, the same result, in the loop order you choose. */
void blur(const Image *in, Image *out, fix scale);

/* Turn the picture a quarter turn clockwise. in is w x h; out is h x w.
 * Finished: keep it, to time rotate_blocked against it. */
void rotate(const Image *in, Image *out);

/* The same rotation, done in b x b tiles (b at least 1). */
void rotate_blocked(const Image *in, Image *out, int b);

#endif
