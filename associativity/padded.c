/* padded.c: the picture of cols1024 (256 rows of 1024 pixels) and the same
 * column loop, but each row is stored PITCH pixels after the one before it.
 * The pixels from 1024 to PITCH - 1 of each row are padding: never filled,
 * never summed.
 *
 * Your task (make test checks it): pick a PITCH that stops the column loop
 * from missing on every pixel in a 32 KiB, 8-way cache with 64-byte lines.
 * The sum must stay the same as cols1024's, and the loops stay as they are:
 * column by column. As in cols.c, cachegrind counts only the part between
 * START and STOP. */
#include <stdint.h>
#include <stdio.h>
#include <valgrind/cachegrind.h>

#define W 1024
#define H 256
#define PITCH 1024   /* pixels from the start of one row to the next */

static uint32_t a[H][PITCH];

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

    printf("width %d, pitch %d: sum %llu\n", W, PITCH, (unsigned long long)sum);
    return 0;
}
