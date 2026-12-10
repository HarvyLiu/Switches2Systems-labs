/* lost: a program that crashes right after it printed a line.
 * Build with -DFLUSH to flush stdout before the crash. */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("saved row 1\n");
#ifdef FLUSH
    fflush(stdout);
#endif
    abort();
}
