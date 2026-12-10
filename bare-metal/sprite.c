/*
 * sprite.c: draw an 8 x 8 sprite on the course machine's screen
 * (emu-project).
 *
 * The screen is 32 x 32 pixels, one word per pixel (0x00RRGGBB), row by
 * row from 0xFFFF8000:
 *   the pixel at column x, row y is the word at 0xFFFF8000 + (y * 32 + x) * 4
 * Draw each sprite pixel as a 4 x 4 block, so the sprite fills the screen:
 * screen pixel (x, y) gets the color sprite[y / 4][x / 4].
 *
 *   make run PROG=sprite      your emulator writes sprite.screen.bin
 *   make test-project         checks every pixel against the colors below
 *
 * Put your own Part 1 sprite in the table: 64 colors, 0x00RRGGBB, eight
 * rows of eight. make test-project reads them from here, so it checks
 * whatever sprite you put in.
 *
 * TODO (emu-project): in main, store every pixel of the screen through a
 * pointer to the screen. Which C keyword does that pointer need?
 */
#include <stdint.h>

#define SCREEN_BASE 0xFFFF8000u

/* The sprite: sprite[row][column]. */
const uint32_t sprite[8][8] = {
  { 0x00203040, 0x00203040, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00203040, 0x00203040 },
  { 0x00203040, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00203040 },
  { 0x00ffd000, 0x00ffd000, 0x00402000, 0x00ffd000, 0x00ffd000, 0x00402000, 0x00ffd000, 0x00ffd000 },
  { 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000 },
  { 0x00ffd000, 0x00402000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00402000, 0x00ffd000 },
  { 0x00ffd000, 0x00ffd000, 0x00402000, 0x00402000, 0x00402000, 0x00402000, 0x00ffd000, 0x00ffd000 },
  { 0x00203040, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00203040 },
  { 0x00203040, 0x00203040, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00ffd000, 0x00203040, 0x00203040 },
};

int main(void) {
  /* TODO: draw the sprite */
  return 0;
}
