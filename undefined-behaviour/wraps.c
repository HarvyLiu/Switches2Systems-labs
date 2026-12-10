/* wraps.c: does adding one ever make a number smaller? */
#include <limits.h>
#include <stdio.h>

int wraps(int x) {
    int y = x + 1;
    return y < x;
}

int main(void) {
    printf("wraps(INT_MAX) = %d\n", wraps(INT_MAX));
    return 0;
}
