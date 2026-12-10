/*
 * sort.c: the Part 8 sort (tests/sort in labs/emu) in freestanding C, for
 * the Part 17 start.s and link.ld, built with the Part 17 flags
 * (labs/bare-metal/Makefile). Insertion sort of the same 16 numbers, the
 * bars drawn before the first pass and after every pass, in the same color.
 * main returns 0, so start.s stores 0 to EXIT.
 */
#include <stdint.h>

#define SCREEN ((volatile uint32_t *)0xFFFF8000u)
#define COLOR 0x00ffaa00u

static int32_t list[16] = {23, 7, 30, 12, 3, 18, 27, 9, 15, 1, 21, 5, 29, 11, 25, 17};

/* One bar per item: row y is as long as item y. */
__attribute__((noinline)) static void draw_all(const int32_t *a, int n, uint32_t color) {
  for (int y = 0; y < n; y++)
    for (int x = 0; x < 32; x++)
      SCREEN[y * 32 + x] = x < a[y] ? color : 0;
}

/* Slide item i left into place. */
__attribute__((noinline)) static void insert(int32_t *a, int i) {
  int32_t v = a[i];
  int j = i;
  while (j > 0 && a[j - 1] > v) {
    a[j] = a[j - 1];
    j--;
  }
  a[j] = v;
}

int main(void) {
  draw_all(list, 16, COLOR);
  for (int i = 1; i < 16; i++) {
    insert(list, i);
    draw_all(list, 16, COLOR);
  }
  return 0;
}
