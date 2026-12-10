/* test_bench: checks every function. One line per test; exits 1 if any fails. */
#include <stdio.h>
#include <stddef.h>
#include "calc.h"
#include "digits.h"

static int failures = 0;

static void check(const char *what, int got, int want) {
    if (got == want) {
        printf("PASS  %s\n", what);
    } else {
        printf("FAIL  %s: got %d, want %d\n", what, got, want);
        failures++;
    }
}

int main(void) {
    check("count_digits(0)", count_digits(0), 1);
    check("count_digits(7)", count_digits(7), 1);
    check("count_digits(2026)", count_digits(2026), 4);

    check("triangle(0)", triangle(0), 0);
    check("triangle(1)", triangle(1), 1);
    check("triangle(4)", triangle(4), 10);

    int lo = -1, hi = -1;
    digit_range(2026, &lo, &hi);
    check("digit_range(2026) lo", lo, 0);
    check("digit_range(2026) hi", hi, 6);
    lo = -1;
    digit_range(475, &lo, NULL);
    check("digit_range(475, &lo, NULL) lo", lo, 4);

    check("lower(2, 7)", lower(2, 7), 2);
    check("lower(7, 2)", lower(7, 2), 2);
    check("lower(-5, 3)", lower(-5, 3), -5);
    check("lower(-5, -8)", lower(-5, -8), -8);

    if (failures == 0)
        printf("ALL PASS\n");
    else
        printf("%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
