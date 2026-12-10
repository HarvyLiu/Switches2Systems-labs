// swap.c: swap two of main's variables.
// This is attempt A from Part 11: it compiles, runs, and swaps nothing.
// Fix it so that it prints:
//   x = 7, y = 3
#include <stdio.h>

void swap(int a, int b) {
    int tmp = a;
    a = b;
    b = tmp;
}

int main(void) {
    int x = 3;
    int y = 7;
    swap(x, y);
    printf("x = %d, y = %d\n", x, y);
    return 0;
}
