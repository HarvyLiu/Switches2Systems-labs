/*
 * chunk.c: a chunk of bytecode as dynamic arrays (vm-bytecode): the
 * bytes (code), the source line of each byte (lines, always as long as
 * code) and the constant pool (constants). Each array grows as Part 14's
 * vector-project did: when it is full, double its capacity (8 at first)
 * with realloc.
 *
 * code and lines share the chunk's count and capacity (each byte has its
 * line); the pool has its own count and capacity (vm.h).
 *
 * TODO chunk: the four functions. check-chunk's driver
 * (tests/chunk/chunk_test.c) calls them directly, under AddressSanitizer;
 * the README ("vm-bytecode") lists what it checks.
 */
#include <stdio.h>
#include <stdlib.h>

#include "vm.h"

/* Stop with a message: this function is not written yet. */
static void todo(const char *what)
{
    fprintf(stderr, "TODO chunk: %s in chunk.c is not written yet\n", what);
    exit(4);
}

/* An empty chunk: no bytes, no constants, no memory yet. */
void init_chunk(Chunk *c)
{
    (void)c;
    todo("init_chunk");
}

/* Append one byte and its source line. */
void write_chunk(Chunk *c, uint8_t byte, int line)
{
    (void)c, (void)byte, (void)line;
    todo("write_chunk");
}

/* Append value to the constant pool and return its index (0, 1, ...).
   Each call adds a new entry, even for a value already in the pool. */
int add_constant(Chunk *c, int32_t value)
{
    (void)c, (void)value;
    todo("add_constant");
    return 0;
}

/* Free the three arrays; the chunk is then empty again (as init_chunk
   leaves it). */
void free_chunk(Chunk *c)
{
    (void)c;
    todo("free_chunk");
}
