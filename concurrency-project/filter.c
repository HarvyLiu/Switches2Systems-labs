/* filter.c: the tile filters (finished). blur_tile is the cache project's
 * blur, cut to one tile: the same sums, the same scale_sum, the same bytes. */
#include "filter.h"

#include <stdint.h>
#include <stdlib.h>

#define FIX_ONE 256
#define SCALE 320 /* 1.25 in 1/256ths, as in the cache project */

/* The average of 9 bytes, times SCALE / FIX_ONE, rounded down, at most 255. */
static uint8_t scale_sum(int sum, int scale) {
  int v = sum * scale / (9 * FIX_ONE);
  return (uint8_t)(v > 255 ? 255 : v);
}

void blur_tile(const Image *in, Image *out, const Tile *t) {
  int w = in->width, h = in->height;
  for (int y = t->y0; y < t->y1; y++) {
    for (int x = t->x0; x < t->x1; x++) {
      for (int c = 0; c < 3; c++) {
        size_t i = ((size_t)y * w + x) * 3 + c;
        if (x == 0 || y == 0 || x == w - 1 || y == h - 1) {
          out->rgb[i] = in->rgb[i]; /* a border pixel: copied */
          continue;
        }
        int sum = 0;
        for (int dy = -1; dy <= 1; dy++)
          for (int dx = -1; dx <= 1; dx++)
            sum += in->rgb[((size_t)(y + dy) * w + (x + dx)) * 3 + c];
        out->rgb[i] = scale_sum(sum, SCALE);
      }
    }
  }
}

void invert_tile(const Image *in, Image *out, const Tile *t) {
  int w = in->width;
  for (int y = t->y0; y < t->y1; y++)
    for (int x = t->x0; x < t->x1; x++)
      for (int c = 0; c < 3; c++) {
        size_t i = ((size_t)y * w + x) * 3 + c;
        out->rgb[i] = (uint8_t)(255 - in->rgb[i]);
      }
}

Tile *make_tiles(int width, int height, int size, int *ntiles) {
  int across = (width + size - 1) / size, down = (height + size - 1) / size;
  Tile *tiles = malloc(sizeof *tiles * (size_t)across * (size_t)down);
  if (tiles == NULL) return NULL;
  for (int ty = 0; ty < down; ty++)
    for (int tx = 0; tx < across; tx++) {
      Tile *t = &tiles[ty * across + tx];
      t->x0 = tx * size;
      t->y0 = ty * size;
      t->x1 = t->x0 + size < width ? t->x0 + size : width;
      t->y1 = t->y0 + size < height ? t->y0 + size : height;
    }
  *ntiles = across * down;
  return tiles;
}

void filter_all(TileFilter f, const Image *in, Image *out, const Tile *tiles, int ntiles) {
  for (int i = 0; i < ntiles; i++) f(in, out, &tiles[i]);
}
