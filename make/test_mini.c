/* test_mini.c: the tests for libmini, and a minimal test runner.
 *
 * Each test is a function full of asserts. main calls the tests one by
 * one and prints a PASS line after each test that gets through. The first
 * assert that fails stops the whole program with a message that names the
 * file, the line and the condition. */
#include <assert.h>
#include <stdio.h>
#include "mini.h"

static void test_clamp(void) {
    assert(clamp(50, 0, 100) == 50);
    assert(clamp(-5, 0, 100) == 0);
    assert(clamp(150, 0, 100) == 100);
}

static void test_digits(void) {
    assert(count_digits(7) == 1);
    assert(count_digits(42) == 2);
    assert(count_digits(2026) == 4);
    assert(count_digits(0) == 1);
}

int main(void) {
    test_clamp();
    printf("PASS  clamp\n");
    test_digits();
    printf("PASS  digits\n");
    printf("All tests passed.\n");
    return 0;
}
