/* winner.c: doubles the larger of two numbers. It has a planted bug. */
#include <stdio.h>

/* Points at the larger of *a and *b, or is NULL when they are equal. */
int *larger(int *a, int *b) {
    if (*a > *b) {
        return a;
    }
    if (*b > *a) {
        return b;
    }
    return NULL;
}

void double_it(int *p) {
    *p = *p * 2;
}

/* Doubles the larger number. When they are equal, nothing changes. */
void boost_winner(int *a, int *b) {
    int *w = larger(a, b);
    double_it(w);
}

int main(void) {
    int x = 3, y = 5;
    boost_winner(&x, &y);
    printf("x = %d, y = %d\n", x, y);

    int s = 4, t = 4;
    boost_winner(&s, &t);
    printf("s = %d, t = %d\n", s, t);
    return 0;
}
