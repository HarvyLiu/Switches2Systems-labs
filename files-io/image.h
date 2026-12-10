/* image.h: a raw RGB picture and the functions that load, save and brighten it. */
#ifndef IMAGE_H
#define IMAGE_H

#include <stddef.h>
#include <stdint.h>

#define IMG_W 16 /* the pictures in this lab are 16 pixels wide ... */
#define IMG_H 16 /* ... and 16 rows tall */

/*
 * A raw RGB file has no header. It is just the pixels, row by row, three bytes
 * each: red, green, blue. Pixel (x, y) starts at byte (y * width + x) * 3.
 */
typedef struct {
  int width;
  int height;
  uint8_t *rgb; /* width * height * 3 bytes, on the heap */
} Image;

/* Bytes in a raw RGB picture of this size. */
size_t image_bytes(int width, int height);

/*
 * Read a raw RGB file of exactly width x height pixels.
 * Returns a new Image (free it with image_free), or NULL if the file cannot be
 * opened or does not hold width * height * 3 bytes. It prints one line to
 * stderr that says what went wrong.
 */
Image *image_load(const char *path, int width, int height);

/*
 * Write img to a new raw RGB file.
 * Returns 0 if every byte was written, -1 otherwise (with a line on stderr).
 */
int image_save(const Image *img, const char *path);

/* Free the pixels and the Image. Freeing NULL does nothing. */
void image_free(Image *img);

/* Add amount (0 to 255) to every red, green and blue byte, stopping at 255. */
void image_brighten(Image *img, int amount);

#endif
