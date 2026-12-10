/* test_picture: checks brighten() and mirror(). One line per test; exits 1 if any fails. */
#include <stdio.h>
#include "picture.h"

static int passed = 0;
static int failed = 0;

static void check(const char *name, uint32_t got, uint32_t want) {
  if (got == want) {
    printf("PASS  %s\n", name);
    passed++;
  } else {
    printf("FAIL  %s: got %06x, want %06x\n", name, (unsigned)got, (unsigned)want);
    failed++;
  }
}

static void fill(uint32_t img[H][W], uint32_t color) {
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      img[y][x] = color;
}

int main(void) {
  uint32_t img[H][W];

  fill(img, 0x102030);
  brighten(img, 64);
  check("brighten: first pixel", img[0][0], 0x506070);
  check("brighten: last pixel", img[H - 1][W - 1], 0x506070);

  fill(img, 0xf01080);
  brighten(img, 64);
  check("brighten: stops at ff", img[3][5], 0xff50c0);

  fill(img, 0x123456);
  brighten(img, 0);
  check("brighten: by 0 changes nothing", img[4][4], 0x123456);

  /* each pixel holds its own row and column: img[2][3] is 0x23 */
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      img[y][x] = (uint32_t)(y * 16 + x);
  mirror(img);
  check("mirror: top-left pixel", img[0][0], 0x07);
  check("mirror: row 2, column 3", img[2][3], 0x24);
  check("mirror: bottom-right pixel", img[H - 1][W - 1], 0x70);
  mirror(img);
  check("mirror: twice gives the picture back", img[5][1], 0x51);

  printf("%d of %d passed\n", passed, passed + failed);
  return failed ? 1 : 0;
}
