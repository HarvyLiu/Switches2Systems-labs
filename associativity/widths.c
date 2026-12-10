/* widths.c: time the column loop of cols.c at two widths, 1000 and 1024
 * pixels, on your own machine. Each picture is 256 rows of uint32_t.
 * Every loop runs REPS times per measurement, and each measurement is taken
 * 5 times; the fastest one is printed, so that one interrupted run does
 * not decide the result. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "seconds.h"

#define H 256
#define REPS 200
#define TRIES 5

/* the column loop, run REPS times over a picture w pixels wide */
static uint64_t cols(const uint32_t *a, int w) {
    uint64_t sum = 0;
    for (int r = 0; r < REPS; r++)
        for (int x = 0; x < w; x++)
            for (int y = 0; y < H; y++)
                sum += a[(size_t)y * w + x];
    return sum;
}

/* the fastest of TRIES runs, in nanoseconds per pixel read */
static double time_cols(int w, uint64_t *sum) {
    uint32_t *a = malloc((size_t)H * w * sizeof *a);
    if (a == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
    for (int i = 0; i < H * w; i++)
        a[i] = (uint32_t)i;
    double best = 1e9;
    for (int t = 0; t < TRIES; t++) {
        double start = seconds();
        *sum = cols(a, w);
        double s = seconds() - start;
        if (s < best)
            best = s;
    }
    free(a);
    return best * 1e9 / ((double)REPS * H * w);
}

int main(void) {
    uint64_t s1000, s1024;
    double t1000 = time_cols(1000, &s1000);
    double t1024 = time_cols(1024, &s1024);
    printf("width 1000: %.2f ns per pixel (sum %llu)\n", t1000, (unsigned long long)s1000);
    printf("width 1024: %.2f ns per pixel (sum %llu)\n", t1024, (unsigned long long)s1024);
    printf("1024 / 1000 = %.1f\n", t1024 / t1000);
    return 0;
}
