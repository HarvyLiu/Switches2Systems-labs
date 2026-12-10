/* test_names: checks my_strlen and copy_name. Prints one line per test;
 * exits 1 if any fails. */
#include <stdio.h>
#include <string.h>
#include "names.h"

static int failures = 0;

static void check(const char *name, int ok, const char *why) {
    if (ok) {
        printf("PASS  %s\n", name);
    } else {
        printf("FAIL  %s: %s\n", name, why);
        failures++;
    }
}

static void check_len(const char *s, size_t want) {
    char name[64];
    char why[64];
    size_t got = my_strlen(s);
    snprintf(name, sizeof name, "my_strlen(\"%s\")", s);
    snprintf(why, sizeof why, "got %zu, want %zu", got, want);
    check(name, got == want, why);
}

int main(void) {
    check_len("", 0);
    check_len("Harvy", 5);
    check_len("a b", 3);

    /* copy_name gets an 8-byte space at the start of area. The other 8
     * bytes are a fence of 'Z's: copy_name must never touch them. */
    char area[16];

    memset(area, 'Z', sizeof area);
    copy_name(area, 8, "Harvy");
    check("short name is copied", strcmp(area, "Harvy") == 0, "area does not hold \"Harvy\"");

    memset(area, 'Z', sizeof area);
    copy_name(area, 8, "ABCDEFGHIJ");
    check("long name stays inside its 8 bytes", area[8] == 'Z',
          "something was written past the 8 bytes");
    check("long name ends with a zero byte", area[7] == '\0', "area[7] is not 0");
    check("long name keeps 7 characters", memcmp(area, "ABCDEFG", 7) == 0,
          "the first 7 bytes are not ABCDEFG");

    if (failures == 0) printf("All tests passed.\n");
    return failures == 0 ? 0 : 1;
}
