/* peek.c: a number to look at, byte by byte, with gdb's x command. */
#include <stdio.h>

int main(void) {
    int n = 0x12345678;
    int *p = &n;
    printf("n = %d\n", *p);
    printf("p = %p\n", (void *)p);
    return 0;
}
