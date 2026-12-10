/* twice.c: the third mistake. The same pixel is freed twice. */
#include <stdio.h>
#include <stdlib.h>
#include "pixel.h"

int main(void) {
    Pixel *p = malloc(sizeof *p);
    p->r = 42;
    free(p);
    printf("freed once\n");
    free(p);
    printf("freed twice\n");
    return 0;
}
