/* greet.c: the library (given). One function and one variable. */
#include <stdio.h>
#include "greet.h"

int greet_count = 0;

void greet(const char *name) {
    greet_count++;
    printf("hello, %s (call %d)\n", name, greet_count);
}
