/* pattern.c: make the generator's picture. */
#include "pattern.h"

Image *image_pattern(int width, int height) {
  Image *img = image_new(width, height);
  if (img == NULL) return NULL;
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      uint8_t *p = &img->rgb[((size_t)y * width + x) * 3];
      p[0] = (uint8_t)(x * 255 / (width - 1));
      p[1] = (uint8_t)(y * 255 / (height - 1));
      p[2] = ((x / 16 + y / 16) % 2) ? 230 : 30;
    }
  }
  return img;
}
