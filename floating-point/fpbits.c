#include <string.h>
#include "fpbits.h"

/* Given: copy the 4 bytes of the float into an integer (no conversion). */
uint32_t float_to_bits(float f) {
    uint32_t bits;
    memcpy(&bits, &f, sizeof bits);
    return bits;
}

/* TODO 1: the sign bit is the top bit. Shift it down. */
unsigned float_sign(uint32_t bits) {
    (void)bits;
    return 0;
}

/* TODO 2: the exponent is the next 8 bits: shift, then mask with 0xFF. */
unsigned float_exp(uint32_t bits) {
    (void)bits;
    return 0;
}

/* TODO 3: the fraction is the low 23 bits: mask them. */
uint32_t float_frac(uint32_t bits) {
    (void)bits;
    return 0;
}

/* TODO 4 (challenge): value = (1 + frac / 2^23) * 2^(exp - 127), negative when
 * the sign bit is 1. Powers of two are exact in a double, so build 2^k with a
 * loop (multiply or divide by 2), not with pow. */
double float_decode(uint32_t bits) {
    (void)bits;
    return 0.0;
}

/* TODO 5: two doubles are "nearly equal" when their difference is smaller than
 * tol. The difference can be negative: write the absolute value yourself.
 * The starter below is the mistake this chapter warns about. */
int nearly_equal(double a, double b, double tol) {
    (void)tol;
    return a == b;
}
