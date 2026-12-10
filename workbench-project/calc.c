#include "calc.h"

int triangle(int n) {
    int total = 0;
    for (int i = 1; i < n; i++)
        total += i;
    return total;
}

int lower(unsigned int a, unsigned int b) {
    if (a < b)
        return a;
    return b;
}
