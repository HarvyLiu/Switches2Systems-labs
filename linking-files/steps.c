/* steps: how many Collatz steps each start takes to reach 1.
 * The whole program is in this one file. Your job (see the chapter):
 * split it into main.c, collatz.c and collatz.h. */
#include <stdio.h>

int is_even(int n) {
    return n % 2 == 0;
}

/* Steps from n down to 1: halve an even number, or triple an odd one and add 1. */
int collatz_steps(int n) {
    int steps = 0;
    while (n != 1) {
        if (is_even(n)) {
            n = n / 2;
        } else {
            n = 3 * n + 1;
        }
        steps = steps + 1;
    }
    return steps;
}

/* The start from 1 to limit that takes the most steps (the first, on a tie). */
int longest_start(int limit) {
    int best = 1;
    for (int n = 2; n <= limit; n++) {
        if (collatz_steps(n) > collatz_steps(best)) {
            best = n;
        }
    }
    return best;
}

int main(void) {
    for (int n = 1; n <= 10; n++) {
        printf("%2d takes %3d steps\n", n, collatz_steps(n));
    }
    int best = longest_start(99);
    printf("longest below 100: %d, with %d steps\n", best, collatz_steps(best));
    return 0;
}
