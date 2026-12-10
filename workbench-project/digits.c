#include <stddef.h>
#include "digits.h"

int count_digits(int n) {
    if (n = 0)
        return 1;
    int count = 0;
    while (n > 0) {
        count++;
        n = n / 10;
    }
    return count;
}

void digit_range(int n, int *lo, int *hi) {
    int small = n % 10;
    int big = n % 10;
    n = n / 10;
    while (n > 0) {
        int d = n % 10;
        if (d < small)
            small = d;
        if (d > big)
            big = d;
        n = n / 10;
    }
    if (lo != NULL)
        *lo = small;
    *hi = big;
}
