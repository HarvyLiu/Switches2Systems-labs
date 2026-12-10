/* imageio.c: read and write an image as text (already written). */
#include <stdio.h>
#include "imageio.h"

long read_pixels(const char *path, Pixel *img, size_t cap) {
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        perror(path);
        return -1;
    }
    size_t n = 0;
    unsigned v;
    int got;
    while ((got = fscanf(f, "%6x", &v)) == 1) {
        if (n == cap) {
            fprintf(stderr, "%s: more than %zu pixels\n", path, cap);
            fclose(f);
            return -1;
        }
        img[n].r = (unsigned char)(v >> 16);
        img[n].g = (unsigned char)(v >> 8);
        img[n].b = (unsigned char)v;
        n++;
    }
    if (got != EOF) {
        fprintf(stderr, "%s: pixel %zu is not six hex digits\n", path, n);
        fclose(f);
        return -1;
    }
    fclose(f);
    return (long)n;
}

int write_pixels(const char *path, const Pixel *img, size_t n) {
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        perror(path);
        return -1;
    }
    for (size_t i = 0; i < n; i++) {
        fprintf(f, "%02X%02X%02X%c", img[i].r, img[i].g, img[i].b,
                (i % ROW_PIXELS == ROW_PIXELS - 1 || i == n - 1) ? '\n' : ' ');
    }
    if (fclose(f) != 0) {
        perror(path);
        return -1;
    }
    return 0;
}
