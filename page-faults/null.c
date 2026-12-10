/* null.c: stores through a null pointer, on purpose. */
#include <stdio.h>

void store(int *p) {
    *p = 42;
}

int main(void) {
    int *p = NULL;
    printf("About to store...\n");
    store(p);
    printf("Stored.\n");
    return 0;
}
