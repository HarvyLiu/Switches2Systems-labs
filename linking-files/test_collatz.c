/* test_collatz: the project's tests. They check your collatz.c and the
 * classmate's digits.c together, so this program is linked from three object
 * files: test_collatz.o, collatz.o and digits.o. Prints one line per test and
 * exits 1 if any fails. Don't edit this file. */
#include <stdio.h>
#include "collatz.h"
#include "digits.h"

static int failures = 0;

static void check(const char *name, int got, int want) {
    if (got == want) {
        printf("PASS  %s\n", name);
    } else {
        printf("FAIL  %s: got %d, want %d\n", name, got, want);
        failures = failures + 1;
    }
}

int main(void) {
    check("collatz_steps(1)", collatz_steps(1), 0);
    check("collatz_steps(6)", collatz_steps(6), 8);
    check("collatz_steps(27)", collatz_steps(27), 111);
    check("longest_start(10)", longest_start(10), 9);
    check("even_digits(2024)", even_digits(2024), 4);
    check("even_digits(1357)", even_digits(1357), 0);
    return failures == 0 ? 0 : 1;
}
