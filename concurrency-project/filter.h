/* filter.h: tiles of a picture, and filters that work on one tile at a time.
 * Finished: you call these, you do not change them. */
#ifndef FILTER_H
#define FILTER_H

#include "image.h"

/* A rectangle of pixels: x from x0 up to (not including) x1, y from y0 up to
 * y1. The tiles of a picture do not overlap, and together they cover it. */
typedef struct {
  int x0, y0, x1, y1;
} Tile;

/* A filter writes the pixels of one tile of out, and reads in. It never
 * writes in, and never writes a pixel of out outside its tile. So two
 * threads can run a filter on two different tiles at the same time. */
typedef void (*TileFilter)(const Image *in, Image *out, const Tile *t);

/* The 3 x 3 blur of the cache project, brightness 1.25, one tile of it.
 * Border pixels are copied. in and out are the same size, at least 3 x 3. */
void blur_tile(const Image *in, Image *out, const Tile *t);

/* Every byte becomes 255 minus itself: a negative of the tile. */
void invert_tile(const Image *in, Image *out, const Tile *t);

/* Cut a width x height picture into tiles of size x size pixels (the last
 * ones in a row or column may be smaller), row by row: tile 0 is the top
 * left. Returns a new array (free it), and puts its length in *ntiles. */
Tile *make_tiles(int width, int height, int size, int *ntiles);

/* The one-thread answer: run f on every tile, in order. */
void filter_all(TileFilter f, const Image *in, Image *out, const Tile *tiles, int ntiles);

#endif
