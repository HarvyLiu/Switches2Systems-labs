/* greet: says hello to the first argument. It never checks argc. */
#include <stdio.h>

int main(int argc, char *argv[]) {
    (void)argc;
    printf("Hello, %s!\n", argv[1]);
    printf("It starts with %c.\n", argv[1][0]);
    return 0;
}
