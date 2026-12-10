/*
 * util.c (given): helpers both chapters use. You do not need to change
 * this file, but read what each function does: your code calls them.
 *
 *   error_at        print "FILE:LINE: error: ..." and count it
 *   todo            what the starter's empty functions call
 *   parse_reg       x0..x31, the ABI names and fp
 *   directive_size  how many bytes a directive line takes (both passes)
 *   emit_directive  pass 2: the bytes of a directive line (36.2)
 *   string_bytes    the bytes of a .string, with its escapes decoded
 */
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "s2as.h"

const char *src_name = "?";
int errors;

void error_at(int num, const char *fmt, ...)
{
    va_list ap;
    fprintf(stderr, "%s:%d: error: ", src_name, num);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    errors++;
}

void todo(const char *what)
{
    fprintf(stderr, "TODO: %s is not written yet\n", what);
    exit(3);
}

/* ------------------------------------------------------------ registers */

static const char *const ABI[32] = {
    "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2", "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
    "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6",
};

int parse_reg(const char *name)
{
    if (name[0] == 'x' && name[1] >= '0' && name[1] <= '9') {
        int r = 0, i = 1;
        if (name[1] == '0' && name[2] != '\0')
            return -1;                          /* x01 is not a register */
        while (name[i] >= '0' && name[i] <= '9' && r <= 31)
            r = r * 10 + (name[i++] - '0');
        return name[i] == '\0' && r <= 31 ? r : -1;
    }
    if (strcmp(name, "fp") == 0)
        return 8;                               /* fp is another name for s0 */
    for (int i = 0; i < 32; i++)
        if (strcmp(name, ABI[i]) == 0)
            return i;
    return -1;
}

/* ------------------------------------------------------------ strings */

/* The bytes a T_STRING token stands for, without its quotes, with the
   escapes \n \t \r \0 \\ \" \' turned into one byte each. No '\0' is
   added. Returns how many bytes, or -1 for an unknown escape or more
   than max bytes. */
int string_bytes(const struct token *t, char *out, int max)
{
    const char *s = t->text;
    size_t n = strlen(s);
    int len = 0;
    if (n < 2 || s[0] != '"' || s[n - 1] != '"')
        return -1;
    for (size_t i = 1; i + 1 < n; i++) {
        int c = (unsigned char)s[i];
        if (c == '\\') {
            switch (s[++i]) {
            case 'n': c = '\n'; break;
            case 't': c = '\t'; break;
            case 'r': c = '\r'; break;
            case '0': c = '\0'; break;
            case '\\': c = '\\'; break;
            case '"': c = '"'; break;
            case '\'': c = '\''; break;
            default: return -1;
            }
        }
        if (len >= max)
            return -1;
        out[len++] = (char)c;
    }
    return len;
}

/* ------------------------------------------------------------ directives */

/* The values of .word, .half and .byte: numbers between commas. Returns
   how many, or -1 after error_at. */
static int data_values(const struct line *ln, int first, int64_t *vals, int64_t lo, int64_t hi)
{
    const char *d = ln->tok[first].text;
    int n = 0;
    for (int i = first + 1; i < ln->ntok; i += 2) {
        const struct token *t = &ln->tok[i];
        if (t->kind != T_NUM) {
            error_at(ln->num, "%s takes numbers separated by commas (got '%s')", d, t->text);
            return -1;
        }
        if (t->value < lo || t->value > hi) {
            error_at(ln->num, "%s values must be between %lld and %lld (got %lld)",
                     d, (long long)lo, (long long)hi, (long long)t->value);
            return -1;
        }
        if (i + 1 < ln->ntok && ln->tok[i + 1].kind != T_COMMA) {
            error_at(ln->num, "%s: expected a comma after '%s'", d, t->text);
            return -1;
        }
        vals[n++] = t->value;
    }
    if (n == 0 || ln->tok[ln->ntok - 1].kind == T_COMMA) {
        error_at(ln->num, "%s needs at least one number, and no comma at the end", d);
        return -1;
    }
    return n;
}

/* The one number after .space or .align, between lo and hi; -1 after error_at. */
static int64_t one_number(const struct line *ln, int first, int64_t lo, int64_t hi)
{
    const char *d = ln->tok[first].text;
    if (ln->ntok != first + 2 || ln->tok[first + 1].kind != T_NUM ||
        ln->tok[first + 1].value < lo || ln->tok[first + 1].value > hi) {
        error_at(ln->num, "%s takes one number from %lld to %lld", d, (long long)lo, (long long)hi);
        return -1;
    }
    return ln->tok[first + 1].value;
}

/* The bytes .align N adds at addr: up to the next multiple of 2^N. */
static int align_pad(uint32_t addr, int64_t n)
{
    uint32_t a = 1u << n;
    return (int)((a - addr % a) % a);
}

/*
 * How many bytes the directive at ln->tok[first] takes when it starts at
 * addr. Both passes call it, so they always agree:
 *   .text .data .globl    0 (.globl takes a name and is otherwise ignored)
 *   .word a, b, ...       4 per value     (-2147483648 to 4294967295)
 *   .half a, b, ...       2 per value     (-32768 to 65535)
 *   .byte a, b, ...       1 per value     (-128 to 255)
 *   .string "..."         the bytes of the string and a 0 byte
 *   .space N              N zero bytes    (0 to 0x60000)
 *   .align N              zero bytes up to the next multiple of 2^N (N 0 to 12);
 *                         in .text, padding words are nop
 * Values are not aligned for you: .word after .byte starts at an odd address.
 * Anything else is an unknown directive. Returns -1 after error_at.
 */
int directive_size(const struct line *ln, int first, uint32_t addr)
{
    const char *d = ln->tok[first].text;
    int64_t vals[MAX_TOKENS], n;
    char buf[MAX_TEXT];
    if (strcmp(d, ".text") == 0 || strcmp(d, ".data") == 0) {
        if (ln->ntok != first + 1) { error_at(ln->num, "%s takes nothing after it", d); return -1; }
        return 0;
    }
    if (strcmp(d, ".globl") == 0) {
        if (ln->ntok != first + 2 || ln->tok[first + 1].kind != T_NAME) { error_at(ln->num, ".globl takes one name"); return -1; }
        return 0;
    }
    if (strcmp(d, ".word") == 0)
        return (n = data_values(ln, first, vals, -2147483648LL, 4294967295LL)) < 0 ? -1 : (int)(4 * n);
    if (strcmp(d, ".half") == 0)
        return (n = data_values(ln, first, vals, -32768, 65535)) < 0 ? -1 : (int)(2 * n);
    if (strcmp(d, ".byte") == 0)
        return (n = data_values(ln, first, vals, -128, 255)) < 0 ? -1 : (int)n;
    if (strcmp(d, ".string") == 0) {
        int len;
        if (ln->ntok != first + 2 || ln->tok[first + 1].kind != T_STRING ||
            (len = string_bytes(&ln->tok[first + 1], buf, sizeof buf)) < 0) {
            error_at(ln->num, ".string takes one string in double quotes (escapes: \\n \\t \\r \\0 \\\\ \\\" \\')");
            return -1;
        }
        return len + 1;
    }
    if (strcmp(d, ".space") == 0)
        return (n = one_number(ln, first, 0, DATA_MAX)) < 0 ? -1 : (int)n;
    if (strcmp(d, ".align") == 0)
        return (n = one_number(ln, first, 0, 12)) < 0 ? -1 : align_pad(addr, n);
    error_at(ln->num, "unknown directive '%s'", d);
    return -1;
}

/*
 * Pass 2: write the bytes of the directive at ln->tok[first], which starts
 * at addr in section sec, with put_bytes (image.c). directive_size has
 * already checked the line in pass 1.
 */
void emit_directive(const struct line *ln, int first, int sec, uint32_t addr)
{
    const char *d = ln->tok[first].text;
    int64_t vals[MAX_TOKENS];
    char buf[MAX_TEXT];
    int size = directive_size(ln, first, addr);
    if (size <= 0)
        return;
    if (strcmp(d, ".word") == 0 || strcmp(d, ".half") == 0 || strcmp(d, ".byte") == 0) {
        int w = d[1] == 'w' ? 4 : d[1] == 'h' ? 2 : 1;
        int n = data_values(ln, first, vals, -2147483648LL, 4294967295LL);
        for (int i = 0; i < n; i++)
            put_bytes(sec, addr + (uint32_t)(w * i), (uint32_t)vals[i], w);
    } else if (strcmp(d, ".string") == 0) {
        int len = string_bytes(&ln->tok[first + 1], buf, sizeof buf);
        for (int i = 0; i < len; i++)
            put_bytes(sec, addr + (uint32_t)i, (uint8_t)buf[i], 1);
        put_bytes(sec, addr + (uint32_t)len, 0, 1);
    } else {
        /* .space and .align: zero bytes; .align in .text pads with nop
           (addi x0, x0, 0) wherever a whole word fits */
        uint32_t at = addr, end = addr + (uint32_t)size;
        while (at < end) {
            if (sec == SEC_TEXT && d[1] == 'a' && at % 4 == 0 && end - at >= 4) {
                put_bytes(sec, at, 0x00000013, 4);
                at += 4;
            } else {
                put_bytes(sec, at++, 0, 1);
            }
        }
    }
}
