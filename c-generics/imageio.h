/* imageio.h: read and write an image as text (already written; you do not edit it).
 * One pixel is six hex digits RRGGBB. Pixels are separated by white space, and
 * the files this lab writes put 16 pixels on each line. */
#ifndef IMAGEIO_H
#define IMAGEIO_H

#include <stddef.h>
#include "pixel.h"

#define ROW_PIXELS 16

/* Read up to cap pixels from path into img. Returns how many, or -1 (and
 * prints a message on stderr) if the file cannot be opened or holds bad text. */
long read_pixels(const char *path, Pixel *img, size_t cap);

/* Write n pixels to path, ROW_PIXELS per line. Returns 0, or -1 (and prints a
 * message on stderr) on any error, including a failed close. */
int write_pixels(const char *path, const Pixel *img, size_t n);

#endif
