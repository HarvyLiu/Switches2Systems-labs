/* Built by make test with this computer's gcc, and never run.
 * Each _Static_assert is a test the compiler does while it compiles: when
 * the sizes on the left and right differ, it stops with
 * "static assertion failed" and the message. Edit predict.h, not this file. */
#include <stddef.h>
#include "predict.h"

_Static_assert(sizeof(char) == LAPTOP_CHAR, "char on laptop");
_Static_assert(sizeof(short) == LAPTOP_SHORT, "short on laptop");
_Static_assert(sizeof(int) == LAPTOP_INT, "int on laptop");
_Static_assert(sizeof(long) == LAPTOP_LONG, "long on laptop");
_Static_assert(sizeof(long long) == LAPTOP_LONG_LONG, "long long on laptop");
_Static_assert(sizeof(int *) == LAPTOP_POINTER, "int * on laptop");
_Static_assert(sizeof(size_t) == LAPTOP_SIZE_T, "size_t on laptop");
