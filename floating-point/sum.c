/* sum.c: 0.1 + 0.2, printed four ways. */
#include <stdio.h>

int main(void) {
    double a = 0.1;
    double b = 0.2;
    double sum = a + b;

    printf("0.1 + 0.2 with %%f     : %f\n", sum);
    printf("0.1 + 0.2 with %%g     : %g\n", sum);
    printf("0.1 + 0.2 with %%.17g  : %.17g\n", sum);
    printf("0.3       with %%.17g  : %.17g\n", 0.3);
    printf("0.1 + 0.2 == 0.3      : %d\n", sum == 0.3);
    return 0;
}
