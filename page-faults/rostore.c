/* rostore.c: writes into a string literal, on purpose. */
#include <stdio.h>

int main(void) {
    char *s = "hello";
    printf("About to write...\n");
    s[0] = 'J';
    printf("%s\n", s);
    return 0;
}
