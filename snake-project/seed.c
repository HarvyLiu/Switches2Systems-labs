/* seed.c: print the first five numbers rand() gives.
 *
 *   ./seed          no srand call at all
 *   ./seed 42       srand(42) first
 *   ./seed time     srand(time(NULL)) first: a different seed every second */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int main(int argc, char *argv[]) {
    printf("RAND_MAX = %d\n", RAND_MAX);
    if (argc == 2) {
        unsigned seed;
        if (strcmp(argv[1], "time") == 0) {
            seed = (unsigned)time(NULL);
        } else {
            seed = (unsigned)strtoul(argv[1], NULL, 10);
        }
        srand(seed);
        printf("srand(%u)\n", seed);
    } else {
        printf("no srand\n");
    }
    for (int i = 0; i < 5; i++) printf("%d\n", rand());
    return 0;
}
