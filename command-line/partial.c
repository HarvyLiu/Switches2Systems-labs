/* partial: stdout text that does not end in a newline. */
#include <stdio.h>

int main(void) {
    printf("working... ");
    fprintf(stderr, "warning\n");
    printf("done\n");
    fprintf(stderr, "bye\n");
    return 0;
}
