/* Built by make test with the RISC-V cross-compiler, and never run.
 * Each _Static_assert is a test the compiler does while it compiles: when
 * the sizes on the left and right differ, it stops with
 * "static assertion failed" and the message. Edit predict.h, not this file. */
#include <stddef.h>
#include "predict.h"

_Static_assert(sizeof(char) == RV32_CHAR, "char on RV32");
_Static_assert(sizeof(short) == RV32_SHORT, "short on RV32");
_Static_assert(sizeof(int) == RV32_INT, "int on RV32");
_Static_assert(sizeof(long) == RV32_LONG, "long on RV32");
_Static_assert(sizeof(long long) == RV32_LONG_LONG, "long long on RV32");
_Static_assert(sizeof(int *) == RV32_POINTER, "int * on RV32");
_Static_assert(sizeof(size_t) == RV32_SIZE_T, "size_t on RV32");
