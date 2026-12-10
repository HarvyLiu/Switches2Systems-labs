/* collatz.c: how many steps does the Collatz rule take to reach 1? */
#include <stdio.h>
#include "collatz.h"

int collatz_steps(unsigned n) {
    int steps = 0;
    while (n != 1) {
        if (n % 2 == 0)
            n = n / 2;
        else
            n = 3 * n + 1;
        steps++;
    }
    return steps;
}

int main(void) {
    printf("%d takes %d steps\n", START, collatz_steps(START));
    return 0;
}
