/* brighten: read a raw RGB picture, make it brighter, write it to a new file. */
#include <stdio.h>

#include "image.h"

#define AMOUNT 64 /* added to every color byte (0x40) */

int main(int argc, char *argv[]) {
  if (argc != 3) {
    fprintf(stderr, "usage: %s in.rgb out.rgb\n", argv[0]);
    return 2;
  }
  Image *img = image_load(argv[1], IMG_W, IMG_H);
  if (img == NULL) return 1;
  image_brighten(img, AMOUNT);
  int rc = image_save(img, argv[2]);
  image_free(img);
  if (rc != 0) return 1;
  printf("wrote %s\n", argv[2]);
  return 0;
}
