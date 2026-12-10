/* main.c: runs one case. `./cases 3` runs case 3.
 * (argv[1] is the number you type after ./cases; Part 15 explains argc and argv.)
 * The inputs below are chosen on purpose: each one hits its case's bug. */
#include <stdio.h>
#include <stdlib.h>
#include "cases.h"

int main(int argc, char **argv) {
    int which = argc > 1 ? atoi(argv[1]) : 0;

    switch (which) {
    case 1:
        printf("case 1: sum_of_squares(4) = %d\n", sum_of_squares(4));
        break;
    case 2:
        printf("case 2: first_score() = %d\n", first_score());
        break;
    case 3:
        printf("case 3: middle(2000000000, 2100000000) = %d\n", middle(2000000000, 2100000000));
        break;
    case 4:
        printf("case 4: grade_for(100) = %c\n", grade_for(100));
        break;
    case 5:
        printf("case 5: low_bits(32) = %u\n", low_bits(32));
        break;
    default:
        fprintf(stderr, "usage: ./cases N   (N is 1 to 5)\n");
        return 2;
    }
    return 0;
}
