/* delay.h: a busy-wait delay (delay.c). */
#ifndef DELAY_H
#define DELAY_H

#include <stdint.h>

/* Count from 0 to n: about n turns of a loop, doing nothing else. */
void delay(uint32_t n);

#endif
