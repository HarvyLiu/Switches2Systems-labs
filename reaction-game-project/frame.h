/*
 * frame.h: a picture of the SSD1306's 128 x 64 pixels in RAM (frame.c),
 * drawn here and then sent over I2C by screen.c. Pure logic: no registers.
 *
 * The layout is the SSD1306's own (datasheet section 8.7): 8 pages of 8
 * rows; in a page, one byte per column, 128 columns, and bit 0 of a byte
 * is the page's top row. So the byte for column c of page p is fb[p * 128 + c].
 */
#ifndef FRAME_H
#define FRAME_H

#include <stdint.h>
#include "game.h"

#define FRAME_COLS  128u
#define FRAME_PAGES 8u
#define FRAME_BYTES (FRAME_COLS * FRAME_PAGES)   /* 1024 */

void frame_clear(uint8_t *fb);              /* every pixel off */
void frame_border(uint8_t *fb);             /* a 1-pixel frame around the edge */

/* Text in page `page` (0-7) from column col, in the course's 5 x 7 font
 * (6 columns a character). It knows the digits, a space, '-' and the
 * letters a b e l m n o s t w; anything else draws as a space. Text past
 * column 127 is cut off. Returns the column after the text. */
uint32_t frame_text(uint8_t *fb, uint32_t page, uint32_t col, const char *s);

/* v in decimal, the same way. */
uint32_t frame_dec(uint8_t *fb, uint32_t page, uint32_t col, uint32_t v);

/* The game's screen (the course's design): a border, then in page 2
 * "last 287 ms", "too soon", "too slow" or "last -", and in page 5
 * "best 251 ms" or "best -". ev is the event that just happened. */
void frame_scores(uint8_t *fb, const struct game *g, uint32_t ev);

#endif
