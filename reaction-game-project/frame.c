/*
 * frame.c: drawing into the frame buffer (frame.h). Pure logic: make
 * test-score checks it on your own computer.
 */
#include "frame.h"

/* The course's own 5 x 7 glyphs: five columns each, bit 0 = top row. */
static const char glyph_chars[] = "0123456789 -abelmnostw";
static const uint8_t glyphs[][5] = {
  {0x3E, 0x41, 0x41, 0x41, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00},   /* 0 1 */
  {0x62, 0x51, 0x49, 0x49, 0x46}, {0x22, 0x41, 0x49, 0x49, 0x36},   /* 2 3 */
  {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39},   /* 4 5 */
  {0x3E, 0x49, 0x49, 0x49, 0x32}, {0x01, 0x71, 0x09, 0x05, 0x03},   /* 6 7 */
  {0x36, 0x49, 0x49, 0x49, 0x36}, {0x26, 0x49, 0x49, 0x49, 0x3E},   /* 8 9 */
  {0x00, 0x00, 0x00, 0x00, 0x00}, {0x08, 0x08, 0x08, 0x08, 0x08},   /* space - */
  {0x20, 0x54, 0x54, 0x54, 0x78}, {0x7F, 0x48, 0x44, 0x44, 0x38},   /* a b */
  {0x38, 0x54, 0x54, 0x54, 0x18}, {0x00, 0x41, 0x7F, 0x40, 0x00},   /* e l */
  {0x7C, 0x04, 0x78, 0x04, 0x78}, {0x7C, 0x08, 0x04, 0x04, 0x78},   /* m n */
  {0x38, 0x44, 0x44, 0x44, 0x38}, {0x48, 0x54, 0x54, 0x54, 0x24},   /* o s */
  {0x04, 0x3F, 0x44, 0x40, 0x20}, {0x3C, 0x40, 0x30, 0x40, 0x3C},   /* t w */
};

void frame_clear(uint8_t *fb) {
  for (uint32_t i = 0; i < FRAME_BYTES; i++) fb[i] = 0;
}

void frame_border(uint8_t *fb) {
  for (uint32_t c = 0; c < FRAME_COLS; c++) {
    fb[c] |= 0x01;                                    /* row 0: page 0, bit 0 */
    fb[7 * FRAME_COLS + c] |= 0x80;                   /* row 63: page 7, bit 7 */
  }
  for (uint32_t p = 0; p < FRAME_PAGES; p++) {
    fb[p * FRAME_COLS] = 0xFF;                        /* column 0 */
    fb[p * FRAME_COLS + FRAME_COLS - 1] = 0xFF;       /* column 127 */
  }
}

/* The glyph for c: its index in glyph_chars, or the space's. */
static uint32_t glyph_of(char c) {
  for (uint32_t i = 0; glyph_chars[i] != '\0'; i++)
    if (glyph_chars[i] == c) return i;
  return 10;
}

uint32_t frame_text(uint8_t *fb, uint32_t page, uint32_t col, const char *s) {
  for (; *s != '\0'; s++) {
    const uint8_t *g = glyphs[glyph_of(*s)];
    for (uint32_t i = 0; i < 6; i++, col++)           /* 5 columns, then a blank one */
      if (page < FRAME_PAGES && col < FRAME_COLS) fb[page * FRAME_COLS + col] = i < 5 ? g[i] : 0;
  }
  return col;
}

uint32_t frame_dec(uint8_t *fb, uint32_t page, uint32_t col, uint32_t v) {
  char buf[11];
  int i = 10;
  buf[i] = '\0';
  do {
    buf[--i] = (char)('0' + v % 10u);
    v /= 10u;
  } while (v != 0);
  return frame_text(fb, page, col, &buf[i]);
}

void frame_scores(uint8_t *fb, const struct game *g, uint32_t ev) {
  frame_clear(fb);
  frame_border(fb);
  if (ev == EV_TOO_SOON) {
    frame_text(fb, 2, 16, "too soon");
  } else if (ev == EV_TOO_SLOW) {
    frame_text(fb, 2, 16, "too slow");
  } else if (ev == EV_TIME) {
    uint32_t col = frame_text(fb, 2, 16, "last ");
    col = frame_dec(fb, 2, col, g->last);
    frame_text(fb, 2, col, " ms");
  } else {
    frame_text(fb, 2, 16, "last -");
  }
  if (g->best != 0) {
    uint32_t col = frame_text(fb, 5, 16, "best ");
    col = frame_dec(fb, 5, col, g->best);
    frame_text(fb, 5, col, " ms");
  } else {
    frame_text(fb, 5, 16, "best -");
  }
}
