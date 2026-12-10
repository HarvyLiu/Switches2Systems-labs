/* table: the same sizes as sizes.c, as a list of numbers the compiler
 * works out. Compile it with -S for any target and read the numbers in the
 * assembly: char, short, int, long, long long, int * and size_t. */
#include <stddef.h>

unsigned int table[] = {
  sizeof(char), sizeof(short), sizeof(int), sizeof(long),
  sizeof(long long), sizeof(int *), sizeof(size_t),
};
