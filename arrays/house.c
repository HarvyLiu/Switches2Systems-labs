/* house.c: the picture, 8 rows of 8 pixels, top row first. */
#include "picture.h"

#define SKY   0x5080c0
#define SUN   0xf0c040
#define ROOF  0x803020
#define WALL  0xc08050
#define DOOR  0x503020
#define GRASS 0x40a040

uint32_t house[H][W] = {
  {SUN,   SUN,   SKY,   SKY,   SKY,   SKY,   SKY,   SKY},
  {SUN,   SUN,   SKY,   SKY,   ROOF,  SKY,   SKY,   SKY},
  {SKY,   SKY,   SKY,   ROOF,  ROOF,  ROOF,  SKY,   SKY},
  {SKY,   SKY,   ROOF,  ROOF,  ROOF,  ROOF,  ROOF,  SKY},
  {SKY,   SKY,   WALL,  WALL,  WALL,  WALL,  WALL,  SKY},
  {SKY,   SKY,   WALL,  DOOR,  WALL,  WALL,  WALL,  SKY},
  {SKY,   SKY,   WALL,  DOOR,  WALL,  WALL,  WALL,  SKY},
  {GRASS, GRASS, GRASS, GRASS, GRASS, GRASS, GRASS, GRASS},
};
