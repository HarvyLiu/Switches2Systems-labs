/* leak.c: one allocation is never freed. */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    int *numbers = malloc(10 * sizeof *numbers);

    for (int i = 0; i < 10; i++) {
        numbers[i] = i * i;
    }
    printf("numbers[9] = %d\n", numbers[9]);
    return 0;
}
