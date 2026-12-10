/* limits.c: what a float and a double cannot do. */
#include <stdio.h>

int main(void) {
    /* Ten steps of 0.1 do not reach 1. */
    double d = 0.0;
    float f = 0.0f;
    for (int i = 0; i < 10; i++) {
        d += 0.1;
        f += 0.1f;
    }
    printf("ten 0.1s as double: %.17g  (== 1.0 is %d)\n", d, d == 1.0);
    printf("ten 0.1s as float : %.9g  (== 1.0f is %d)\n", (double)f, f == 1.0f);

    /* Whole numbers stop being exact at 2^24 (float) and 2^53 (double). */
    float big_f = 16777216.0f;
    double big_d = 9007199254740992.0;
    printf("16777216f + 1 == 16777216f : %d\n", big_f + 1.0f == big_f);
    printf("2^53 + 1 == 2^53           : %d\n", big_d + 1.0 == big_d);

    /* Far too big for a double. */
    double huge = 1e308;
    printf("1e308 * 10 = %g\n", huge * 10.0);

    /* Digits: the same third, in two sizes. */
    float third_f = 1.0f / 3.0f;
    double third_d = 1.0 / 3.0;
    printf("float  1/3 = %.9g\n", (double)third_f);
    printf("double 1/3 = %.17g\n", third_d);
    return 0;
}
