/*
 * util.c: helpers for s2cc (given). You do not need to change this file.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "util.h"

const char *src_name = "?";

static FILE *out_file;          /* the output file, once it is open */
static const char *out_path;

void error_at(int line, const char *fmt, ...)
{
    va_list ap;   /* the arguments after fmt, handed on to vfprintf */

    fprintf(stderr, "%s:%d: error: ", src_name, line);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    if (out_file) {             /* a half-written output is worse than none */
        fclose(out_file);
        remove(out_path);
    }
    exit(1);
}

void *xcalloc(size_t count, size_t size)
{
    void *p = calloc(count, size);
    if (!p) {
        fprintf(stderr, "s2cc: out of memory\n");
        exit(2);
    }
    return p;
}

char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "s2cc: cannot open %s\n", path);
        exit(2);
    }
    size_t cap = 4096, len = 0, n;
    char *buf = xcalloc(cap, 1);
    while ((n = fread(buf + len, 1, cap - len - 1, f)) > 0) {
        len += n;
        if (cap - len < 2) {      /* full: double it (keep room for '\0') */
            char *bigger = xcalloc(cap * 2, 1);
            for (size_t i = 0; i < len; i++)
                bigger[i] = buf[i];
            free(buf);
            buf = bigger;
            cap *= 2;
        }
    }
    if (ferror(f)) {
        fprintf(stderr, "s2cc: cannot read %s\n", path);
        exit(2);
    }
    fclose(f);
    buf[len] = '\0';
    return buf;
}

FILE *open_output(const char *path)
{
    out_file = fopen(path, "w");
    if (!out_file) {
        fprintf(stderr, "s2cc: cannot write %s\n", path);
        exit(2);
    }
    out_path = path;
    return out_file;
}

void close_output(void)
{
    if (ferror(out_file) || fclose(out_file) != 0) {
        fprintf(stderr, "s2cc: cannot write %s\n", out_path);
        remove(out_path);
        exit(2);
    }
    out_file = NULL;
}

/*
 * s2cc never frees its tokens and its tree: they are needed until the
 * end, and when the program exits the operating system takes all of its
 * memory back. LeakSanitizer (on with -fsanitize=address) would report
 * that as a leak and change the exit status, so this function, which
 * AddressSanitizer looks for when the program starts, turns leak checks
 * off. Every other check stays on. hard_rss_limit_mb stops s2cc once it
 * uses 1 GB, far more than any test needs: a lexer loop that makes a token
 * without moving past its character would otherwise fill the machine's
 * memory in seconds.
 */
const char *__asan_default_options(void);
const char *__asan_default_options(void)
{
    return "detect_leaks=0:hard_rss_limit_mb=1024";
}
