/* layout.c: prints where each member of struct entry sits in memory. */
#include <stdio.h>
#include <stddef.h>
#include "entry.h"

int main(void) {
    /* %zu prints a size_t, which is what sizeof and offsetof give. */
    printf("sizeof(struct entry) = %zu\n", sizeof(struct entry));
    printf("  kind   at offset %zu\n", offsetof(struct entry, kind));
    printf("  name   at offset %zu\n", offsetof(struct entry, name));
    printf("  year   at offset %zu\n", offsetof(struct entry, year));
    printf("  id     at offset %zu\n", offsetof(struct entry, id));
    printf("  active at offset %zu\n", offsetof(struct entry, active));
    return 0;
}
