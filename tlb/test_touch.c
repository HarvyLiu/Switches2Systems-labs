/* test_touch.c: check touch() on small arrays, where every int can be
 * looked at. Each check prints PASS or FAIL, and the program exits 1 if
 * any check failed. */
#include <stdio.h>
#include <stdlib.h>
#include "touch.h"

static int failed = 0;

/* Run touch() on a fresh array and compare every int with what it should be. */
static void check(const char *name, long pages, long jump, long trials, int spread) {
    long n_ints = pages * jump;
    int *a = calloc((size_t)n_ints, sizeof(int));
    if (a == NULL) {
        printf("FAIL  %s: out of memory\n", name);
        failed = 1;
        return;
    }
    touch(a, pages, jump, trials, spread);
    for (long i = 0; i < n_ints; i++) {
        long n = i / jump;
        long want_at = n * jump + (spread ? (n % 64) * 16 : 0);
        int want = i == want_at ? (int)trials : 0;
        if (a[i] != want) {
            printf("FAIL  %s: a[%ld] = %d, want %d\n", name, i, a[i], want);
            failed = 1;
            free(a);
            return;
        }
    }
    printf("PASS  %s\n", name);
    free(a);
}

int main(void) {
    check("plain, 3 pages of 1024 ints, 5 passes", 3, 1024, 5, 0);
    check("plain, 10 pages of 4 ints (OSTEP's 16-byte pages), 2 passes", 10, 4, 2, 0);
    check("spread, 70 pages of 1024 ints, 3 passes", 70, 1024, 3, 1);
    check("one page, one pass", 1, 1024, 1, 0);
    return failed;
}
