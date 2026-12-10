/* image.c: make, load, save and free a raw RGB picture (finished in files-io). */
#include "image.h"

#include <stdio.h>
#include <stdlib.h>

size_t image_bytes(int width, int height) {
  return (size_t)width * (size_t)height * 3;
}

Image *image_new(int width, int height) {
  Image *img = malloc(sizeof *img);
  uint8_t *rgb = calloc(image_bytes(width, height), 1);
  if (img == NULL || rgb == NULL) {
    free(img);
    free(rgb);
    return NULL;
  }
  img->width = width;
  img->height = height;
  img->rgb = rgb;
  return img;
}

Image *image_load(const char *path, int width, int height) {
  size_t n = image_bytes(width, height);
  FILE *f = fopen(path, "rb");
  if (f == NULL) {
    perror(path);
    return NULL;
  }
  Image *img = malloc(sizeof *img);
  uint8_t *rgb = malloc(n);
  if (img == NULL || rgb == NULL) {
    fprintf(stderr, "%s: out of memory\n", path);
    free(img);
    free(rgb);
    fclose(f);
    return NULL;
  }
  size_t got = fread(rgb, 1, n, f);
  fclose(f);
  if (got != n) {
    fprintf(stderr, "%s: expected %zu bytes, got %zu\n", path, n, got);
    free(img);
    free(rgb);
    return NULL;
  }
  img->width = width;
  img->height = height;
  img->rgb = rgb;
  return img;
}

int image_save(const Image *img, const char *path) {
  size_t n = image_bytes(img->width, img->height);
  FILE *f = fopen(path, "wb");
  if (f == NULL) {
    perror(path);
    return -1;
  }
  int rc = 0;
  if (fwrite(img->rgb, 1, n, f) != n) {
    fprintf(stderr, "%s: could not write all %zu bytes\n", path, n);
    rc = -1;
  }
  if (fclose(f) != 0) { /* buffered bytes are written here, so this can fail too */
    perror(path);
    rc = -1;
  }
  return rc;
}

void image_free(Image *img) {
  if (img == NULL) return;
  free(img->rgb);
  free(img);
}
