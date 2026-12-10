/* late: two lines on stdout, one on stderr, each ending in a newline.
 * Run it as ./late and as ./late | cat, and compare the order. */
#include <stdio.h>

int main(void) {
    printf("one\n");
    fprintf(stderr, "ERROR: two\n");
    printf("three\n");
    return 0;
}
