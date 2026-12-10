/* kit.h: the declarations of Harvy's kit, small functions from Parts 10
 * and 11. Every .c file that calls or defines them includes this file. */
#ifndef KIT_H
#define KIT_H

#include <stdint.h>

/* numbers.c */
int max2(int a, int b);            /* the larger of a and b */
int sum_to(int n);                 /* 1 + 2 + ... + n, and 0 when n < 1 */
int fact(int n);                   /* n! (fits in an int up to n = 12) */
int count_ones(uint32_t x);        /* how many bits of x are 1 */

/* pointers.c */
void swap(int *a, int *b);         /* exchange *a and *b */
int span(int x, int y);            /* the distance from the smaller to the larger */

/* color.c */
uint32_t brightest(uint32_t color);  /* the largest channel of 0x00RRGGBB */

#endif
