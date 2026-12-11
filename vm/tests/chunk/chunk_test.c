/*
 * chunk_test.c: check-chunk's driver (given). It calls your chunk.c
 * directly; the checker builds it with AddressSanitizer and UBSan, so a
 * write past the end of an array, or a use of memory that realloc has
 * moved, stops it with a report (and LeakSanitizer reports, at exit, an
 * array that free_chunk did not free). It prints one line per test in the
 * checker's format and exits 1 if any failed. Its stdout is line-buffered,
 * so the lines printed before a sanitizer stops it are not lost.
 */
#include <stdio.h>
#include <stdlib.h>

#include "vm.h"

#define BYTES 100000
#define CONSTANTS 300

static int failed;

static void result(int ok, const char *name, const char *why)
{
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) {
        printf("        %s\n", why);
        failed = 1;
    }
}

static int is_empty(const Chunk *c)
{
    return c->count == 0 && c->capacity == 0 && c->code == NULL && c->lines == NULL
        && c->constants.count == 0 && c->constants.capacity == 0 && c->constants.values == NULL;
}

int main(void)
{
    char why[200];
    Chunk c;

    setvbuf(stdout, NULL, _IOLBF, 0);   /* each line out at once (above) */

    /* A chunk full of garbage, as a local variable is before init_chunk. */
    for (size_t i = 0; i < sizeof c; i++)
        ((unsigned char *)&c)[i] = 0xa5;
    init_chunk(&c);
    result(is_empty(&c), "init_chunk",
           "after init_chunk, every count and capacity should be 0 and every pointer NULL");

    /* 100,000 bytes, each with its line. */
    int ok = 1, changes = 0, last = c.capacity;
    for (int i = 0; i < BYTES && ok; i++) {
        write_chunk(&c, (uint8_t)(i * 7), i / 3 + 1);
        if (c.count != i + 1) {
            snprintf(why, sizeof why, "after %d writes, count is %d", i + 1, c.count);
            ok = 0;
        } else if (c.capacity < c.count) {
            snprintf(why, sizeof why, "after %d writes, capacity %d is less than count", i + 1, c.capacity);
            ok = 0;
        }
        if (c.capacity != last) {
            changes++;
            last = c.capacity;
        }
    }
    for (int i = 0; i < BYTES && ok; i++)
        if (c.code[i] != (uint8_t)(i * 7) || c.lines[i] != i / 3 + 1) {
            snprintf(why, sizeof why, "byte %d is %d on line %d; it should be %d on line %d",
                     i, c.code[i], c.lines[i], (uint8_t)(i * 7), i / 3 + 1);
            ok = 0;
        }
    result(ok, "write_chunk: 100000 bytes and their lines", why);
    snprintf(why, sizeof why, "the capacity changed %d times in %d writes: when the array is full, "
             "double it (vector-project), not add a fixed amount", changes, BYTES);
    result(ok && changes <= 40, "write_chunk: the capacity doubles", why);

    /* 300 constants: each call adds a new entry. */
    ok = 1;
    changes = 0;
    last = c.constants.capacity;
    for (int i = 0; i < CONSTANTS && ok; i++) {
        int32_t v = (int32_t)((uint32_t)i * 2654435761u);   /* all different, some negative */
        int k = add_constant(&c, i % 10 == 9 ? 5 : v);
        if (k != i) {
            snprintf(why, sizeof why, "add_constant number %d returned %d; it should return %d", i + 1, k, i);
            ok = 0;
        } else if (c.constants.count != i + 1) {
            snprintf(why, sizeof why, "after %d constants, constants.count is %d", i + 1, c.constants.count);
            ok = 0;
        }
        if (c.constants.capacity != last) {
            changes++;
            last = c.constants.capacity;
        }
    }
    for (int i = 0; i < CONSTANTS && ok; i++) {
        int32_t v = i % 10 == 9 ? 5 : (int32_t)((uint32_t)i * 2654435761u);
        if (c.constants.values[i] != v) {
            snprintf(why, sizeof why, "constant %d is %d; it should be %d", i, c.constants.values[i], v);
            ok = 0;
        }
    }
    result(ok, "add_constant: 300 constants, one entry per call", why);
    snprintf(why, sizeof why, "the pool's capacity changed %d times in %d constants: double it", changes, CONSTANTS);
    result(ok && changes <= 20, "add_constant: the capacity doubles", why);
    result(c.count == BYTES, "add_constant leaves the code alone", "count changed while adding constants");

    free_chunk(&c);
    result(is_empty(&c), "free_chunk", "after free_chunk, the chunk should be empty again, as init_chunk leaves it");

    /* Used again after free_chunk. */
    write_chunk(&c, 42, 7);
    add_constant(&c, -1);
    result(c.count == 1 && c.code[0] == 42 && c.lines[0] == 7 && c.constants.count == 1 && c.constants.values[0] == -1,
           "a freed chunk can be used again", "after free_chunk, one write_chunk and one add_constant did not give one byte and one constant");
    free_chunk(&c);
    return failed;
}
