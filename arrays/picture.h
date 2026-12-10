/* picture.h: an 8 x 8 picture as a 2D array of pixels. */
#ifndef PICTURE_H
#define PICTURE_H

#include <stdint.h>

#define W 8 /* pixels in a row */
#define H 8 /* rows */

/*
 * One pixel is 0x00RRGGBB, as on the course's screen: red in bits 16-23,
 * green in bits 8-15, blue in bits 0-7. img[y][x] is row y, column x;
 * row 0 is the top row.
 */

/* The picture in house.c. */
extern uint32_t house[H][W];

/* Print img as hex text: one row per line, one RRGGBB per pixel. */
void print_hex(uint32_t img[H][W]);

/* c + amount, but never more than 0xff. c is one color channel (0 to 0xff). */
unsigned add_clamped(unsigned c, int amount);

/* Add amount (0 to 255) to the red, green and blue of every pixel. */
void brighten(uint32_t img[H][W], int amount);

/* Flip img left to right: column x swaps places with column W - 1 - x. */
void mirror(uint32_t img[H][W]);

#endif
