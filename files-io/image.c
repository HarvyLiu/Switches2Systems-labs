/* image.c: load, save, free and brighten a raw RGB picture. */
#include "image.h"

#include <stdio.h>
#include <stdlib.h>

size_t image_bytes(int width, int height) {
  return (size_t)width * (size_t)height * 3;
}

Image *image_load(const char *path, int width, int height) {
  /*
   * TODO 1. Open path for reading ("rb") and check that fopen worked
   * (perror(path) and return NULL if not). Allocate the Image and its pixels
   * with malloc, and check both. Read the bytes with one fread call and
   * compare what it returned with the number you asked for. Close the file on
   * every path, free whatever you allocated before every NULL return, and
   * print one line to stderr when the file is too short.
   */
  (void)path;
  (void)width;
  (void)height;
  return NULL;
}

int image_save(const Image *img, const char *path) {
  /*
   * TODO 2. Open path for writing ("wb") and check that fopen worked. Write
   * the pixels with one fwrite call and check what it returned. Then call
   * fclose and check ITS result too: buffered bytes may only reach the file
   * when it closes. Return 0 only if everything worked.
   */
  (void)img;
  (void)path;
  return -1;
}

void image_free(Image *img) {
  if (img == NULL) return;
  free(img->rgb);
  free(img);
}

void image_brighten(Image *img, int amount) {
  size_t n = image_bytes(img->width, img->height);
  for (size_t i = 0; i < n; i++) {
    int v = img->rgb[i] + amount;
    img->rgb[i] = (uint8_t)(v > 255 ? 255 : v);
  }
}
