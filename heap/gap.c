/* gap.c: how far apart does your malloc put two small blocks, and what
 * does it say when a request is far too big? */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    char *a = malloc(3);
    char *b = malloc(3);
    printf("second - first = %td bytes\n", b - a);
    volatile size_t huge = (size_t)-1;
    char *c = malloc(huge);
    printf("malloc(huge) is %s\n", c == NULL ? "NULL" : "a pointer");
    free(a);
    free(b);
    return 0;
}
