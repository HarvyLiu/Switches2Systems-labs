/* color.c: colors packed into one word as 0x00RRGGBB (Part 10). */
#include "kit.h"

uint32_t brightest(uint32_t color) {
  uint32_t red = (color >> 16) & 0xFF;
  uint32_t green = (color >> 8) & 0xFF;
  uint32_t blue = color & 0xFF;
  uint32_t alpha = color >> 24;
  uint32_t top = red;
  if (green > top) {
    top = green;
  }
  if (blue > top) {
    top = blue;
  }
  return top;
}
