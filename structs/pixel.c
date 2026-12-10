#include "pixel.h"

int pixel_gray(const Pixel *p) {
    /* TODO: return the average of p's three members. */
    (void)p;
    return 0;
}

void pixel_invert(Pixel *p) {
    /* TODO: each member becomes 255 minus itself. Use p->r, p->g, p->b. */
    (void)p;
}

void image_brighten(Pixel *img, size_t n, int amount) {
    /* TODO: for each of the n pixels, add amount to every member, but
     * never go over 255. Write img[i].r or (img + i)->r. */
    (void)img;
    (void)n;
    (void)amount;
}
