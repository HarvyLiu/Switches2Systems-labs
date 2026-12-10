/* test_fixed: checks the functions in fixed.c. Prints one line per test;
 * exits 1 if any fails. */
#include <stdio.h>
#include <string.h>
#include "fixed.h"

static int failures = 0;

/* Each result is flushed at once, so a crash (or a sanitizer stop) cannot
 * swallow the lines printed before it. */
static void flush(void) {
    fflush(stdout);
}

static void check_text(int32_t hundredths, const char *want) {
    char buf[32];

    format_hundredths(buf, sizeof buf, hundredths);
    if (strcmp(buf, want) == 0) {
        printf("PASS  format_hundredths(%d) is \"%s\"\n", (int)hundredths, want);
    } else {
        printf("FAIL  format_hundredths(%d): got \"%s\", want \"%s\"\n", (int)hundredths, buf, want);
        failures++;
    }
    flush();
}

static void check_fix(const char *what, int32_t got, int32_t want) {
    if (got == want) {
        printf("PASS  %s is %d\n", what, (int)want);
    } else {
        printf("FAIL  %s: got %d, want %d\n", what, (int)got, (int)want);
        failures++;
    }
    flush();
}

int main(void) {
    check_text(2150, "21.50");
    check_text(2005, "20.05");
    check_text(5, "0.05");
    check_text(0, "0.00");
    check_text(-5, "-0.05");
    check_text(-1250, "-12.50");
    check_text(-105, "-1.05");

    check_fix("fix_from_int(21)", fix_from_int(21), 5376);
    check_fix("fix_mul(1.5, 2.25)", fix_mul(384, 576), 864);
    check_fix("fix_mul(-1.5, 2.25)", fix_mul(-384, 576), -864);
    check_fix("fix_mul(200, 200)", fix_mul(fix_from_int(200), fix_from_int(200)), fix_from_int(40000));
    check_fix("fix_div(1, 3)", fix_div(fix_from_int(1), fix_from_int(3)), 85);
    check_fix("fix_div(1.5, 2.25)", fix_div(384, 576), 170);
    check_fix("fix_div(-1.5, 2.25)", fix_div(-384, 576), -170);
    check_fix("fix_to_hundredths(21.5)", fix_to_hundredths(5504), 2150);
    check_fix("fix_to_hundredths(2/256)", fix_to_hundredths(2), 1);
    check_fix("fix_to_hundredths(1/8)", fix_to_hundredths(32), 13);
    check_fix("fix_to_hundredths(-1/8)", fix_to_hundredths(-32), -13);

    if (failures == 0) {
        printf("All tests passed.\n");
        return 0;
    }
    printf("%d test(s) failed.\n", failures);
    return 1;
}
