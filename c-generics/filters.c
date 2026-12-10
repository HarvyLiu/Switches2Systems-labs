/* filters.c: the c-generics lab. Write the functions marked TODO (see pixel.h).
 * The starter does nothing yet, so `make test` fails until you do. */
#include <stdlib.h>
#include <string.h>
#include "pixel.h"

unsigned brightness(Pixel p) {
    return (299u * p.r + 587u * p.g + 114u * p.b) / 1000u;
}

Pixel invert(Pixel p) {
    /* TODO: return 255 - each channel. */
    return p;
}

Pixel grayscale(Pixel p) {
    /* TODO: make all three channels equal to brightness(p). */
    return p;
}

Pixel threshold(Pixel p) {
    /* TODO: white if brightness(p) >= 128, black otherwise. */
    return p;
}

void apply_to_pixels(Pixel *img, size_t n, Pixel (*fn)(Pixel)) {
    /* TODO: call fn on every pixel and store the result back. */
    (void)img;
    (void)n;
    (void)fn;
}

int cmp_brightness(const void *a, const void *b) {
    /* TODO: a and b point at Pixel values. Compare brightness first, then
     * r, g and b. Do not subtract: compare with < and > instead. */
    (void)a;
    (void)b;
    return 0;
}

void sort_by_brightness(Pixel *img, size_t n) {
    /* TODO: one call to qsort. */
    (void)img;
    (void)n;
}

void reverse_items(void *base, size_t n, size_t size) {
    /* TODO: swap item 0 with item n-1, item 1 with item n-2, and so on.
     * base is a void *: do the pointer arithmetic on an unsigned char *. */
    (void)base;
    (void)n;
    (void)size;
}
