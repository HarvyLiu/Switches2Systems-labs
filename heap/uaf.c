/* uaf.c: the second mistake. The pixel is read after it was freed. */
#include <stdio.h>
#include <stdlib.h>
#include "pixel.h"

int main(void) {
    Pixel *p = malloc(sizeof *p);
    p->r = 42;
    printf("red is %d\n", p->r);
    free(p);
    printf("after free: %d\n", p->r);   /* p still holds the old address */
    return 0;
}
