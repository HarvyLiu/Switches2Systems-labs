/* digits.c: a classmate's module for the same project. Don't edit it. */
#include "digits.h"

int is_even(int d) {
    return d % 2 == 0;
}

int even_digits(int n) {
    int count = 0;
    do {
        if (is_even(n % 10)) {
            count = count + 1;
        }
        n = n / 10;
    } while (n > 0);
    return count;
}
