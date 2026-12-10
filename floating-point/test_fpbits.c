/* test_fpbits: checks float_sign, float_exp, float_frac, float_decode and
 * nearly_equal. Prints one line per test; exits 1 if any fails. */
#include <stdio.h>
#include "fpbits.h"

static int failures = 0;

static void check(const char *name, int ok, const char *why) {
    if (ok) {
        printf("PASS  %s\n", name);
    } else {
        printf("FAIL  %s: %s\n", name, why);
        failures++;
    }
}

static void check_sign(const char *name, float f, unsigned want) {
    unsigned got = float_sign(float_to_bits(f));
    char why[64];
    snprintf(why, sizeof why, "got %u, want %u", got, want);
    check(name, got == want, why);
}

static void check_exp(const char *name, float f, unsigned want) {
    unsigned got = float_exp(float_to_bits(f));
    char why[64];
    snprintf(why, sizeof why, "got %u, want %u", got, want);
    check(name, got == want, why);
}

static void check_frac(const char *name, float f, uint32_t want) {
    uint32_t got = float_frac(float_to_bits(f));
    char why[64];
    snprintf(why, sizeof why, "got 0x%x, want 0x%x", (unsigned)got, (unsigned)want);
    check(name, got == want, why);
}

static void check_decode(const char *name, float f) {
    double got = float_decode(float_to_bits(f));
    double want = (double)f;
    char why[80];
    snprintf(why, sizeof why, "got %.17g, want %.17g", got, want);
    check(name, got == want, why);
}

int main(void) {
    check_sign("float_sign(-2.5f)", -2.5f, 1);
    check_sign("float_sign(6.5f)", 6.5f, 0);

    check_exp("float_exp(6.5f)", 6.5f, 129);
    check_exp("float_exp(-2.5f)", -2.5f, 128);
    check_exp("float_exp(0.1f)", 0.1f, 123);
    check_exp("float_exp(1.0f)", 1.0f, 127);

    check_frac("float_frac(6.5f)", 6.5f, 0x500000);
    check_frac("float_frac(0.1f)", 0.1f, 0x4ccccd);
    check_frac("float_frac(1.0f)", 1.0f, 0);

    check_decode("float_decode(6.5f)", 6.5f);
    check_decode("float_decode(-2.5f)", -2.5f);
    check_decode("float_decode(0.1f)", 0.1f);

    double a = 0.1;
    double b = 0.2;
    check("0.1 + 0.2 is nearly 0.3", nearly_equal(a + b, 0.3, 1e-9),
          "the difference is far smaller than 1e-9");
    check("0.3 is nearly 0.1 + 0.2 (either order)", nearly_equal(0.3, a + b, 1e-9),
          "the difference may be negative: take care of the sign");
    check("1.0 is not nearly 1.1", !nearly_equal(1.0, 1.1, 1e-9),
          "a difference of 0.1 is not smaller than 1e-9");

    if (failures == 0) printf("All tests passed.\n");
    return failures == 0 ? 0 : 1;
}
