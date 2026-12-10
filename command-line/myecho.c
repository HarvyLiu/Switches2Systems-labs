/* myecho: print the words you give it, like echo. (Starter: not finished.)
 *
 *   ./myecho a b c       prints   a b c                (words joined by single spaces, then a newline)
 *   ./myecho -n a b      prints   a b                  (no newline at the end)
 *   ./myecho             prints   usage: myecho [-n] word...   on stderr, nothing on stdout, and exits with status 2
 *   ./myecho -n          the same usage message: there is no word to print
 *
 * Only a -n in the first position is an option; a -n later is an ordinary word.
 */
#include <stdio.h>

int main(int argc, char *argv[]) {
    if (argc > 1) {
        printf("%s\n", argv[1]);
    }
    return 0;
}
