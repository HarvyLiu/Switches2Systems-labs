/* tlb.c: OSTEP's TLB homework (Chapter 19). Touch one int in each of PAGES
 * pages, again and again, and print the time per access.
 *
 *   ./tlb PAGES          the plain loop: the first int of each page
 *   ./tlb PAGES spread   page n touched at byte (n % 64) * 64 instead
 *
 * The loop runs about 20 million accesses in all (at least 20 passes), and
 * the whole measurement is taken 5 times; the fastest one is printed, so that
 * one interrupted run does not decide the result. The Makefile builds it
 * with -O0, so the compiler keeps every access (the homework asks how to
 * keep it from removing the loop; this is one answer).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "touch.h"

#define ACCESSES 20000000L
#define TRIES 5

static double now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e9 + (double)t.tv_nsec;
}

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 3 || (argc == 3 && strcmp(argv[2], "spread") != 0)) {
        fprintf(stderr, "usage: %s PAGES [spread]\n", argv[0]);
        return 1;
    }
    long pages = atol(argv[1]);
    int spread = argc == 3;
    long jump = sysconf(_SC_PAGESIZE) / (long)sizeof(int); /* ints per page */
    if (pages < 1 || (spread && jump < 1024)) {
        fprintf(stderr, "PAGES must be 1 or more (and spread needs pages of 4 KiB or more)\n");
        return 1;
    }
    long trials = ACCESSES / pages;
    if (trials < 20)
        trials = 20;
    int *a = calloc((size_t)(pages * jump), sizeof(int));
    if (a == NULL) {
        fprintf(stderr, "out of memory\n");
        return 1;
    }
    touch(a, pages, jump, 1, spread); /* the first touch of each page makes the kernel hand it out, which is slow (a later chapter shows how): not timed */
    double best = 1e30;
    for (int t = 0; t < TRIES; t++) {
        double start = now_ns();
        touch(a, pages, jump, trials, spread);
        double ns = (now_ns() - start) / ((double)trials * (double)pages);
        if (ns < best)
            best = ns;
    }
    printf("%5ld pages: %5.2f ns per access\n", pages, best);
    int ok = a[0] == 1 + TRIES * trials; /* use the array, so the loop stays */
    free(a);
    return ok ? 0 : 2;
}
