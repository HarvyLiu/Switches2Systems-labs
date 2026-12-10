/* pixel.h: the pixel type and the functions of the c-generics lab.
 * Write the functions marked TODO in filters.c. */
#ifndef PIXEL_H
#define PIXEL_H

#include <stddef.h>

typedef struct {
    unsigned char r, g, b;
} Pixel;

/* How bright a pixel looks, 0 to 255: (299 r + 587 g + 114 b) / 1000,
 * in integer math. Green counts most, blue least. Already written. */
unsigned brightness(Pixel p);

/* Three filters: each takes one pixel and returns the changed pixel. */
Pixel invert(Pixel p);    /* 255 - each channel */
Pixel grayscale(Pixel p); /* all three channels become brightness(p) */
Pixel threshold(Pixel p); /* white (255,255,255) if brightness(p) >= 128, else black */

/* Replace every pixel img[i] (i from 0 to n-1) with fn(img[i]). */
void apply_to_pixels(Pixel *img, size_t n, Pixel (*fn)(Pixel));

/* A qsort comparator for Pixel: a negative number if the pixel a points to is
 * darker than the one b points to, a positive number if it is brighter.
 * For equal brightness, order by r, then g, then b, so the sort result is the
 * same every time (qsort is not stable). */
int cmp_brightness(const void *a, const void *b);

/* Sort img[0..n-1] from darkest to brightest with qsort and cmp_brightness. */
void sort_by_brightness(Pixel *img, size_t n);

/* Reverse any array in place: base points at n items of size bytes each. */
void reverse_items(void *base, size_t n, size_t size);

#endif
