/* wait.h: a delay timed by the board timer (wait.c). */
#ifndef WAIT_H
#define WAIT_H

#include <stdint.h>

/* Return after us microseconds of board time. */
void wait_us(uint32_t us);

#endif
