/* trample.c: strcpy copies past the end of name and lands in victim.
 *
 * The struct keeps name and victim side by side, in this order, so we
 * know exactly what sits after the 8 bytes of name. (Structs get their
 * own chapter next.) Build it at -O0, as the chapter does.
 */
#include <stdio.h>
#include <string.h>

struct record {
    char name[8];
    int victim;
};

int main(void) {
    struct record r;
    r.victim = 7;
    printf("before: victim = %d\n", r.victim);
    strcpy(r.name, "ABCDEFGHIJ");
    printf("after:  victim = %d (0x%x)\n", r.victim, r.victim);
    printf("name:   %s\n", r.name);
    return 0;
}
