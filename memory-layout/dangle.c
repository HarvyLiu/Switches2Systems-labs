/* dangle.c: a function that returns the address of its own local variable. */
#include <stdio.h>

int *make_number(void) {
    int n = 42;
    return &n;
}

int other(int x) {
    int y = x + 1;
    return y;
}

int main(void) {
    int *p = make_number();
    printf("p = %p\n", (void *)p);
    int first = *p;
    other(7);
    int second = *p;
    printf("first read:  %d\n", first);
    printf("second read: %d\n", second);
    return 0;
}
