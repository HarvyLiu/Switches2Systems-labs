#ifndef LABEL_H
#define LABEL_H

#include <stddef.h>

/* Writes the text "ticket N" (N is the number n) into out, which has room
 * for size bytes, and returns out. The text always ends with a zero byte;
 * if it does not fit, it is cut short. */
char *make_label(char *out, size_t size, int n);

#endif
