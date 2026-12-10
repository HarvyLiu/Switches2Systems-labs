#include <stdio.h>

/* Not in powers.h: this file declares powers.c's helper itself. */
int power(int base, int exp);

int main(void) {
    printf("2 to the 10th is %d\n", power(2, 10));
    return 0;
}
