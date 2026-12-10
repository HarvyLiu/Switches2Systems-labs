#include <stdio.h>
#include <string.h>
#include "names.h"

size_t my_strlen(const char *s) {
    /* TODO: count the characters before the '\0'. */
    (void)s;
    return 0;
}

void copy_name(char *dst, size_t size, const char *src) {
    /* TODO: strcpy never looks at size, so a long name overflows dst.
     * Replace it with a call that is told the size of dst. */
    (void)size;
    strcpy(dst, src);
}
