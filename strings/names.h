/* names.h: two small string functions for the strings lab. */
#ifndef NAMES_H
#define NAMES_H

#include <stddef.h>

/* The number of characters in s, not counting the '\0' at the end. */
size_t my_strlen(const char *s);

/* Copy the string src into dst, an array of size bytes. Never write more
 * than size bytes: if src is too long, keep as much as fits, and always
 * end dst with '\0'. */
void copy_name(char *dst, size_t size, const char *src);

#endif
