/* filter.c: run one filter over an image file (already written; you do not edit it).
 *
 *   ./filter <invert|grayscale|threshold|sort|reverse> <in> <out>
 *
 * The first three filters live in a table of names and function pointers.
 * "sort" and "reverse" work on the whole list of pixels. */
#include <stdio.h>
#include <string.h>
#include "imageio.h"

#define MAX_PIXELS 4096

struct filter {
    const char *name;
    Pixel (*fn)(Pixel);
};

static const struct filter filters[] = {
    {"invert", invert},
    {"grayscale", grayscale},
    {"threshold", threshold},
};

int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "usage: %s <invert|grayscale|threshold|sort|reverse> <in> <out>\n", argv[0]);
        return 2;
    }
    static Pixel img[MAX_PIXELS];
    long n = read_pixels(argv[2], img, MAX_PIXELS);
    if (n < 0) return 1;

    const char *name = argv[1];
    int known = 0;
    for (size_t i = 0; i < sizeof filters / sizeof filters[0]; i++) {
        if (strcmp(name, filters[i].name) == 0) {
            apply_to_pixels(img, (size_t)n, filters[i].fn);
            known = 1;
        }
    }
    if (!known && strcmp(name, "sort") == 0) {
        sort_by_brightness(img, (size_t)n);
        known = 1;
    } else if (!known && strcmp(name, "reverse") == 0) {
        reverse_items(img, (size_t)n, sizeof img[0]);
        known = 1;
    }
    if (!known) {
        fprintf(stderr, "%s: no filter called %s\n", argv[0], name);
        return 2;
    }
    if (write_pixels(argv[3], img, (size_t)n) != 0) return 1;
    printf("%s: %ld pixels, %s -> %s\n", name, n, argv[2], argv[3]);
    return 0;
}
