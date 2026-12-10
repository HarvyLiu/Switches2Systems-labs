#include <stdio.h>
#include "powers.h"

int main(void) {
    for (int n = 1; n <= 4; n++) {
        printf("%d  %2d  %2d\n", n, square(n), cube(n));
    }
    return 0;
}
