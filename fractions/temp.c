/* temp.c: prints temperatures with integer arithmetic only. */
#include <stdio.h>
#include "fixed.h"

static void show(const char *label, int32_t hundredths) {
    char buf[16];

    format_hundredths(buf, sizeof buf, hundredths);
    printf("%-12s %s\n", label, buf);
}

int main(void) {
    show("sensor 1", 2150);
    show("sensor 2", 2005);
    show("sensor 3", 5);
    show("sensor 4", -5);
    show("sensor 5", -1250);

    fix a = fix_div(fix_from_int(3), fix_from_int(2)); /* 1.5  */
    fix b = fix_div(fix_from_int(9), fix_from_int(4)); /* 2.25 */
    show("1.5 * 2.25", fix_to_hundredths(fix_mul(a, b)));
    show("1 / 3", fix_to_hundredths(fix_div(fix_from_int(1), fix_from_int(3))));
    return 0;
}
