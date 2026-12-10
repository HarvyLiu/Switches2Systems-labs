/* test_memory: checks next_ticket and make_label. Prints one line per test;
 * exits 1 if any fails. */
#include <stdio.h>
#include <string.h>
#include "label.h"
#include "ticket.h"

static int failures = 0;

static void check(const char *name, int ok, const char *why) {
    if (ok) {
        printf("PASS  %s\n", name);
    } else {
        printf("FAIL  %s: %s\n", name, why);
        failures++;
    }
}

int main(void) {
    int a = next_ticket();
    int b = next_ticket();
    int c = next_ticket();
    check("first ticket is 1", a == 1, "next_ticket() did not return 1");
    check("tickets count up", b == 2 && c == 3, "the second and third calls did not return 2 and 3");

    char one[16];
    char two[16];
    memset(one, '?', sizeof one);
    memset(two, '?', sizeof two);
    char *r1 = make_label(one, sizeof one, 1);
    char *r2 = make_label(two, sizeof two, 2);
    check("make_label returns the caller's array", r1 == one && r2 == two,
          "the returned pointer is not the array that was passed in");
    check("two labels stay apart", strcmp(one, "ticket 1") == 0 && strcmp(two, "ticket 2") == 0,
          "the arrays do not hold \"ticket 1\" and \"ticket 2\"");

    char small[4];
    memset(small, '?', sizeof small);
    make_label(small, sizeof small, 12345);
    check("a long label is cut to fit", strcmp(small, "tic") == 0,
          "a 4-byte array should hold tic and a zero byte");

    if (failures == 0) printf("All tests passed.\n");
    return failures == 0 ? 0 : 1;
}
