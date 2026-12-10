/* wrong_cmp.c: a comparator with the wrong parameter types.
 * qsort wants int (*)(const void *, const void *). */
#include <stdlib.h>
#include "pixel.h"

static int by_red(const Pixel *a, const Pixel *b) {
    return (int)a->r - (int)b->r;
}

void sort_by_red(Pixel *img, size_t n) {
    qsort(img, n, sizeof img[0], by_red);
}
