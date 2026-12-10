/* main.c: a small program that uses libmini. */
#include <stdio.h>
#include "mini.h"

int main(void) {
    printf("digits in 2026: %d\n", count_digits(2026));
    printf("clamp(150, 0, 100): %d\n", clamp(150, 0, 100));
    return 0;
}
