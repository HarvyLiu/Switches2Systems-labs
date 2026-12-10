/* calls.h: the functions and the table that calls.s defines, as C sees
   them, and the C functions and variables that calls.s uses. */
#ifndef CALLS_H
#define CALLS_H

#include <stdint.h>

/* Checkpoint 1: C calls assembly. */
uint32_t sum_words(const uint32_t *p, uint32_t n);    /* p[0] + ... + p[n-1] */
uint64_t mul_wide(uint32_t a, uint32_t b);            /* a * b, all 64 bits */
int32_t sum9(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e,
             int32_t f, int32_t g, int32_t h, int32_t i); /* a + ... + i */

/* Checkpoint 2: assembly calls C. */
uint32_t sum_squares(uint32_t n);    /* square(1) + ... + square(n) */
void map_ints(int32_t (*f)(int32_t), const int32_t *in, int32_t *out,
              uint32_t n);           /* out[k] = f(in[k]) for k < n */

/* Checkpoint 3: data shared by name. */
uint32_t get_scale(void);            /* returns C's scale */
void bump_count(void);               /* adds 1 to C's count */
extern const uint32_t asm_primes[5]; /* 2, 3, 5, 7, 11 */

/* In C (tests/cside.c): what calls.s calls and reads. */
uint32_t square(uint32_t x);
int32_t negate(int32_t x);
extern uint32_t scale;
extern uint32_t count;

#endif
