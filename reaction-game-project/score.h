/* score.h: one line of the score log on the UART (score.c). Pure logic. */
#ifndef SCORE_H
#define SCORE_H

#include <stdint.h>
#include "game.h"

#define SCORE_LINE_MAX 48   /* a score line is shorter than this, with its '\0' */

/* The line for event ev, ending in '\n', in buf (SCORE_LINE_MAX bytes):
 *   EV_TIME      "round 3: 287 ms (best 251 ms)\n"
 *   EV_TOO_SOON  "round 4: too soon\n"
 *   EV_TOO_SLOW  "round 5: too slow\n"
 * and "" for every other event. Returns the line's length (0 for ""). */
uint32_t score_line(char *buf, const struct game *g, uint32_t ev);

#endif
