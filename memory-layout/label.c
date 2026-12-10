#include <stdio.h>
#include "label.h"

char *make_label(char *out, size_t size, int n) {
    char text[32];     /* BUG: this array is gone when the function returns */
    snprintf(text, sizeof text, "ticket %d", n);
    (void)out;
    (void)size;
    return text;
}
