/*
 * util.h: small helpers every part of s2cc uses (given; util.c).
 */
#ifndef UTIL_H
#define UTIL_H

#include <stddef.h>
#include <stdio.h>

/* The input file's name, for messages (main.c sets it). */
extern const char *src_name;

/*
 * Report an error in the source and stop: prints
 *     FILE:LINE: error: MESSAGE
 * on stderr, removes the output file if it was opened, and exits with
 * status 1. Call it like printf:
 *     error_at(tok->line, "expected ';' before '%s'", tok->text);
 */
void error_at(int line, const char *fmt, ...);

/* calloc that never returns NULL: it stops s2cc instead (status 2). */
void *xcalloc(size_t count, size_t size);

/* The whole file as one string, ending in '\0'. Exits with status 2 if
 * the file cannot be read. */
char *read_file(const char *path);

/* Open the output file for writing, and remember it, so that error_at can
 * remove a half-written file. Exits with status 2 if it cannot. */
FILE *open_output(const char *path);

/* Close the output file. Exits with status 2 if the write failed. */
void close_output(void);

#endif
