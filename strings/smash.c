/* smash.c: a plain char array overflowed by strcpy. */
#include <stdio.h>
#include <string.h>

void greet(const char *name) {
    char buf[8];
    strcpy(buf, name);
    printf("hello, %s\n", buf);
}

int main(void) {
    greet("Harvy");
    greet("Harvy, the very curious student");
    return 0;
}
