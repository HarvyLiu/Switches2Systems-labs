/* pixel.c: the heap lab. Write the three functions below (see pixel.h).
 * The starter does nothing yet, so `make test` fails until you do. */
#include <stdlib.h>
#include "pixel.h"

Pixel *pixel_new(unsigned char r, unsigned char g, unsigned char b) {
    /* TODO: allocate one Pixel with malloc(sizeof *p), check for NULL,
     * set the three channels, and return the pointer. */
    (void)r;
    (void)g;
    (void)b;
    return NULL;
}

Pixel *pixel_mix(const Pixel *a, const Pixel *b) {
    /* TODO: return a new pixel with the average of each channel. Reuse
     * pixel_new. Do not allocate anything you do not return. */
    (void)a;
    (void)b;
    return NULL;
}

void pixel_free(Pixel *p) {
    /* TODO: give p back. */
    (void)p;
}
