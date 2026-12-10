/* chase.c: follow a chain of indexes through arrays of growing size, and
 * time one step of the chain at each size.
 *
 * next[i] holds the index to visit after i. The chain is one big loop
 * through every element, in a shuffled order, so the CPU cannot guess the
 * next address: each read must wait for the one before it. When the array
 * no longer fits in a faster level of memory, each step gets slower. */
#include <stdio.h>
#include <stdlib.h>
#include "seconds.h"

#define STEPS 20000000L   /* steps of the chain timed at each size */

volatile size_t sink;     /* keeps the compiler from dropping the loop */

int main(void) {
    srand(1);
    for (size_t kib = 16; kib <= 256 * 1024; kib *= 4) {
        size_t n = kib * 1024 / sizeof(size_t);
        size_t *next = malloc(n * sizeof *next);
        if (next == NULL) {
            printf("not enough memory for %zu KiB\n", kib);
            return 1;
        }
        /* Shuffle 0, 1, ..., n-1 into one loop (Sattolo's shuffle). */
        for (size_t i = 0; i < n; i++)
            next[i] = i;
        for (size_t i = n - 1; i > 0; i--) {
            size_t j = (size_t)rand() % i;
            size_t t = next[i];
            next[i] = next[j];
            next[j] = t;
        }

        size_t at = 0;
        double t0 = seconds();
        for (long s = 0; s < STEPS; s++)
            at = next[at];
        double t1 = seconds();
        sink = at;

        printf("%7zu KiB: %6.2f ns per step\n", kib, (t1 - t0) / STEPS * 1e9);
        free(next);
    }
    return 0;
}
