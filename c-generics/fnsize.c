/* fnsize.c: how big is a pointer to a function? */
#include <stdio.h>

int twice(int x) {
    return 2 * x;
}

int main(void) {
    int (*f)(int) = twice;
    printf("sizeof(void *)       = %zu\n", sizeof(void *));
    printf("sizeof(int (*)(int)) = %zu\n", sizeof f);
    printf("f(21)                = %d\n", f(21));
    return 0;
}
