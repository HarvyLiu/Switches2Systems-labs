/* screen.h: the SSD1306 display at I2C address 0x3C (screen.c), showing
 * the game's last and best times (frame.c draws them). */
#ifndef SCREEN_H
#define SCREEN_H

#include <stdint.h>
#include "game.h"

#define OLED_ADDR 0x3C

/* Start I2C0, set the display up and switch it on; prints a line saying
 * whether it answered. */
void screen_init(void);

/* Draw the game's screen for event ev (frame_scores) and send it: prints
 * "screen: round N drawn, NACKs 0". */
void screen_show(const struct game *g, uint32_t ev);

#endif
