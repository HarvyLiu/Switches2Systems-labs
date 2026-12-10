/* pixel.h: a color as three bytes, and three functions on it. */
#ifndef PIXEL_H
#define PIXEL_H

#include <stddef.h>

typedef struct {
    unsigned char r, g, b;
} Pixel;

/* The average of r, g and b, rounded down: (r + g + b) / 3. */
int pixel_gray(const Pixel *p);

/* Turn p into its negative: each of r, g and b becomes 255 minus itself. */
void pixel_invert(Pixel *p);

/* Add amount (zero or more) to r, g and b of each of the n pixels in img.
 * A member that would go over 255 stays at 255. */
void image_brighten(Pixel *img, size_t n, int amount);

#endif
