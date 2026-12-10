// warnings.c: a small report that compiles, runs, and is wrong.
// Build it with warnings on and fix every one:
//   gcc -Wall -Wextra -o warnings warnings.c
// When it is fixed, it prints exactly these two lines:
//   balance under the limit
//   total: 3000000000
#include <stdio.h>

int main(void) {
    int score = 3;
    int lives = 9;
    int balance = -20;
    unsigned int limit = 100;
    long long total = score * 1000000000LL;

    if (score = 5) {
        printf("perfect score!\n");
    }
    if (balance < limit) {
        printf("balance under the limit\n");
    }
    printf("total: %d\n", total);
    return 0;
}
