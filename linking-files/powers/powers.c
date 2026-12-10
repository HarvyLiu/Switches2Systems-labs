#include "powers.h"

/* base multiplied by itself exp times */
int power(int base, int exp) {
    int result = 1;
    for (int i = 0; i < exp; i++) {
        result = result * base;
    }
    return result;
}

int square(int x) {
    return power(x, 2);
}

int cube(int x) {
    return power(x, 3);
}
