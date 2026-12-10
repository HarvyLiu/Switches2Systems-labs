/* picture.c: functions that work on a picture, one pixel at a time. */
#include <stdio.h>
#include "picture.h"

void print_hex(uint32_t img[H][W]) {
  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) {
      if (x > 0)
        printf(" ");
      printf("%06x", (unsigned)img[y][x]);
    }
    printf("\n");
  }
}

unsigned add_clamped(unsigned c, int amount) {
  int v = (int)c + amount;
  return v > 0xff ? 0xff : (unsigned)v;
}

void brighten(uint32_t img[H][W], int amount) {
  /*
   * TODO: visit every pixel, row by row: y from 0 to H - 1, and in each
   * row x from 0 to W - 1. For each pixel:
   *   - take it apart into red, green and blue (shift, then mask with 0xff);
   *   - brighten each channel with add_clamped(channel, amount);
   *   - put the three channels back together and store the pixel.
   */
  (void)img;
  (void)amount;
}

void mirror(uint32_t img[H][W]) {
  /*
   * TODO (challenge): in each row, swap column x with column W - 1 - x.
   * Careful: how many swaps does one row need?
   */
  (void)img;
}
