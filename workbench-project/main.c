/* bench: try each function in calc.c and digits.c once. */
#include <stdio.h>
#include "calc.h"
#include "digits.h"

int main(void) {
    printf("triangle(4) = %d\n", triangle(4));
    printf("count_digits(2026) = %d\n", count_digits(2026));
    int lo, hi;
    digit_range(2026, &lo, &hi);
    printf("digit_range(2026): from %d to %d\n", lo, hi);
    printf("lower(-5, 3) = %d\n", lower(-5, 3));
    return 0;
}
