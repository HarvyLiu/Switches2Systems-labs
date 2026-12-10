/* fpbits.h: pick the three fields out of a 32-bit float, and back. */
#ifndef FPBITS_H
#define FPBITS_H

#include <stdint.h>

/* Given. The 32 bits of a float, as an unsigned integer. */
uint32_t float_to_bits(float f);

/* The sign bit: 0 or 1. */
unsigned float_sign(uint32_t bits);

/* The 8-bit exponent field, 0 to 255, with the bias still in it. */
unsigned float_exp(uint32_t bits);

/* The 23-bit fraction field. */
uint32_t float_frac(uint32_t bits);

/* The value of a normal float (exponent field 1 to 254), computed from the
 * three fields. Use only + - * / and loops. */
double float_decode(uint32_t bits);

/* 1 when a and b differ by less than tol, else 0. */
int nearly_equal(double a, double b, double tol);

#endif
