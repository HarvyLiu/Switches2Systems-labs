/*
 * showenv.c: print environment variables by name, with getenv.
 *   ./showenv HOME GREETING
 */
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        const char *value = getenv(argv[i]);
        if (value == NULL)
            printf("%s is not set\n", argv[i]);
        else
            printf("%s=%s\n", argv[i], value);
    }
    return 0;
}
