/* digits.c: the other file in libmini. */
#include "mini.h"

int count_digits(unsigned n) {
    int count = 0;
    while (n > 0) {
        count++;
        n = n / 10;
    }
    return count;
}
