/* mapread.c: prints one pixel of a 16-pixel-wide raw RGB picture (the
   Part 15 format: three bytes per pixel, row by row, no header), read
   through mmap instead of fread.
     ./mapread sample.rgb 0 0     prints pixel (0, 0) */
#include <stdio.h>
#include <stdlib.h>

#include "mapfile.h"

#define WIDTH 16

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "usage: %s FILE X Y\n", argv[0]);
        return 2;
    }
    long x = strtol(argv[2], NULL, 10);
    long y = strtol(argv[3], NULL, 10);

    size_t size;
    const unsigned char *data = map_file(argv[1], &size);
    if (data == NULL) {
        return 1;
    }
    printf("mapped %zu bytes\n", size);

    long at = (y * WIDTH + x) * 3;
    if (x < 0 || x >= WIDTH || y < 0 || at + 3 > (long)size) {
        fprintf(stderr, "%s: no pixel (%ld, %ld)\n", argv[1], x, y);
        unmap_file(data, size);
        return 1;
    }
    printf("pixel (%ld, %ld) at byte %ld: %02x %02x %02x\n", x, y, at, data[at], data[at + 1], data[at + 2]);
    unmap_file(data, size);
    return 0;
}
