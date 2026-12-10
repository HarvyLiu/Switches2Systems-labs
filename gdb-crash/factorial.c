/* factorial.c: n! = n * (n-1) * ... * 1, and 0! is 1. It has a planted bug. */
#include <stdio.h>

int factorial(int n) {
    if (n == 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

int main(void) {
    printf("5! = %d\n", factorial(5));
    printf("1! = %d\n", factorial(1));
    printf("0! = %d\n", factorial(0));
    return 0;
}
