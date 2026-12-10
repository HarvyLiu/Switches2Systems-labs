/* systimer.h: time in microseconds from the SYSTIMER (systimer.c). */
#ifndef SYSTIMER_H
#define SYSTIMER_H

#include <stdint.h>

void systimer_init(void);          /* turn on the SYSTIMER's clock; call once */
uint32_t now_us(void);             /* microseconds since reset; wraps after 2^32 us (about 71.6 minutes) */
void delay_us(uint32_t us);        /* wait at least `us` microseconds */

#endif
