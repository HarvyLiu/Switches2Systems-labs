/* leak.c: the first mistake. The only pointer to the first pixel is
 * overwritten, so that block can never be freed. */
#include <stdio.h>
#include <stdlib.h>
#include "pixel.h"

int main(void) {
    Pixel *p = malloc(sizeof *p);
    p->r = 255;
    p->g = 128;
    p->b = 0;
    p = malloc(sizeof *p);   /* the first pixel is now lost */
    p->r = 0;
    p->g = 0;
    p->b = 255;
    printf("made 2 pixels\n");
    free(p);
    return 0;
}
