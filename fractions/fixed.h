/* fixed.h: fixed-point numbers for the fractions lab.
 *
 * A `fix` is a whole number of 1/256ths, stored in an int32_t. So the
 * stored integer 384 means 384 / 256 = 1.5, and 256 means 1.0. */
#ifndef FIXED_H
#define FIXED_H

#include <stddef.h>
#include <stdint.h>

typedef int32_t fix;

#define FIX_ONE 256 /* the stored integer for 1.0 */

/* The whole number n as a fix. (Written for you.) */
fix fix_from_int(int n);

/* a + b. (Written for you: the scales already match.) */
fix fix_add(fix a, fix b);

/* a * b. Both inputs and the result are in 1/256ths. */
fix fix_mul(fix a, fix b);

/* a / b. Both inputs and the result are in 1/256ths. b is not 0. */
fix fix_div(fix a, fix b);

/* The value of a in hundredths, rounded to the nearest hundredth, with a
 * tie going away from zero. For example 5504 (which is 21.5) gives 2150,
 * and 32 (which is 0.125) gives 13. */
int32_t fix_to_hundredths(fix a);

/* Write hundredths as decimal text into buf, which has size bytes (the zero
 * byte included): 2150 becomes "21.50", 5 becomes "0.05", -5 becomes
 * "-0.05". Use integer arithmetic only. */
void format_hundredths(char *buf, size_t size, int32_t hundredths);

#endif
