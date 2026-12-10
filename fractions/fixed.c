/* fixed.c: your work for the fractions lab. Four functions are marked TODO.
 * The starter versions compile but are wrong: make test shows how. */
#include <stdio.h>
#include "fixed.h"

fix fix_from_int(int n) {
    return n * FIX_ONE;
}

fix fix_add(fix a, fix b) {
    return a + b;
}

/* TODO: the product of two 1/256ths numbers is in 1/65536ths. */
fix fix_mul(fix a, fix b) {
    return a * b;
}

/* TODO: dividing two 1/256ths numbers cancels the scale. */
fix fix_div(fix a, fix b) {
    return a / b;
}

/* TODO: round to the nearest hundredth. */
int32_t fix_to_hundredths(fix a) {
    return a * 100 / FIX_ONE;
}

/* TODO: negative numbers. */
void format_hundredths(char *buf, size_t size, int32_t hundredths) {
    snprintf(buf, size, "%d.%02d", hundredths / 100, hundredths % 100);
}
