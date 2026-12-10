/* cols.c: sum a picture of uint32_t pixels column by column.
 *
 * The picture is H rows of W pixels, stored row by row. W is set when you
 * build it (make builds cols1000 with -DW=1000 and cols1024 with -DW=1024).
 * One column of 256 pixels is only 256 lines of the cache, 16 KiB, which
 * is half of a 32 KiB L1. So in a cache with no conflicts, the column loop
 * would miss about once per line, not once per pixel.
 *
 * cachegrind measures only the part between START and STOP (run it with
 * --instr-at-start=no), so its counts are the column loop's alone. */
#include <stdint.h>
#include <stdio.h>
#include <valgrind/cachegrind.h>

#ifndef W
#define W 1000
#endif
#define H 256

static uint32_t a[H][W];

int main(void) {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            a[y][x] = (uint32_t)(x + y);

    uint64_t sum = 0;
    CACHEGRIND_START_INSTRUMENTATION;
    for (int x = 0; x < W; x++)        /* column by column */
        for (int y = 0; y < H; y++)
            sum += a[y][x];
    CACHEGRIND_STOP_INSTRUMENTATION;

    printf("width %d: sum %llu\n", W, (unsigned long long)sum);
    return 0;
}
