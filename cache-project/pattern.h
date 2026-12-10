/* pattern.h: the test picture the generator writes. */
#ifndef PATTERN_H
#define PATTERN_H

#include "image.h"

/* A new width x height picture (both at least 2): red grows to the right,
 * green grows downward, and blue makes a checkerboard of 16-pixel squares.
 * NULL if there is no memory. */
Image *image_pattern(int width, int height);

#endif
