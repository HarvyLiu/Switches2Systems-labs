/* rowcol.c: add up every pixel of a big picture twice, row by row and
 * column by column, and time both. The same pixels and the same additions;
 * only the order of the two loops changes. */
#include <stdio.h>
#include <stdint.h>
#include "seconds.h"

#ifndef W
#define W 4000          /* pixels per row */
#endif
#ifndef H
#define H 4000          /* rows */
#endif
#define REPS 5          /* time each loop 5 times and keep the fastest */

uint32_t pic[H][W];     /* 4000 x 4000 x 4 bytes = 64,000,000 bytes, row-major */

/* Row by row: x changes fastest, so the loop reads memory in order. */
uint64_t sum_rows(void) {
    uint64_t sum = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            sum += pic[y][x];
    return sum;
}

/* Column by column: the same additions, with the two loops swapped.
 * TODO: write it. The outer loop walks x, the inner loop walks y. */
uint64_t sum_cols(void) {
    uint64_t sum = 0;
    return sum;
}

int main(void) {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            pic[y][x] = (uint32_t)(y * W + x);

    uint64_t rows = sum_rows();
    uint64_t cols = sum_cols();
    if (cols != rows) {
        printf("FAIL  sum_cols: got %llu, want %llu\n", (unsigned long long)cols, (unsigned long long)rows);
        return 1;
    }

    double best_rows = 1e9, best_cols = 1e9;
    for (int r = 0; r < REPS; r++) {
        double t0 = seconds();
        rows = sum_rows();
        double t1 = seconds();
        cols = sum_cols();
        double t2 = seconds();
        if (t1 - t0 < best_rows) best_rows = t1 - t0;
        if (t2 - t1 < best_cols) best_cols = t2 - t1;
    }
    printf("picture: %d x %d pixels, %zu bytes\n", W, H, sizeof pic);
    printf("rows: %.6f s (fastest of %d)\n", best_rows, REPS);
    printf("cols: %.6f s (fastest of %d)\n", best_cols, REPS);
    if (cols != rows) {
        printf("FAIL  the sums changed between runs\n");
        return 1;
    }
    printf("same sum: %llu\n", (unsigned long long)rows);
    return 0;
}
