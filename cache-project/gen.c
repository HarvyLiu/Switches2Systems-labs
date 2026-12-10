/* gen: write a test picture of any size as a raw RGB file.
 *
 *   ./gen 3000 2000 big.rgb     a big picture for timing (18,000,000 bytes)
 *   ./gen 60 40 small.rgb       a small one to look at in the browser
 */
#include <stdio.h>
#include <stdlib.h>

#include "image.h"
#include "pattern.h"

int main(int argc, char *argv[]) {
  if (argc != 4) {
    fprintf(stderr, "usage: %s width height out.rgb\n", argv[0]);
    return 2;
  }
  int w = atoi(argv[1]);
  int h = atoi(argv[2]);
  if (w < 3 || h < 3 || w > 20000 || h > 20000) {
    fprintf(stderr, "%s: width and height must be 3 to 20000\n", argv[0]);
    return 2;
  }
  Image *img = image_pattern(w, h);
  if (img == NULL) {
    fprintf(stderr, "%s: out of memory\n", argv[0]);
    return 1;
  }
  int rc = image_save(img, argv[3]);
  image_free(img);
  if (rc != 0) return 1;
  printf("wrote %s: %d x %d pixels, %zu bytes\n", argv[3], w, h, image_bytes(w, h));
  return 0;
}
