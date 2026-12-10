/* count: read standard input to the end and count its lines. */
#include <stdio.h>

int main(void) {
    int c;
    int lines = 0;
    while ((c = getchar()) != EOF) {
        if (c == '\n') {
            lines++;
        }
    }
    printf("lines: %d\n", lines);
    return 0;
}
