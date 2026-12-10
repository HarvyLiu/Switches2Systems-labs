/*
 * compare.c: compares what your emulator printed or wrote with the course's
 * expected files, and explains the first difference in words. run.sh calls
 * it; you do not need to change it.
 *
 *   compare dis    YOURS EXPECTED   disassembly (-d), line by line; spacing
 *                                   and ABI register names do not matter
 *   compare dump   YOURS EXPECTED   register dumps (-r): pc and x0 to x31, and
 *                                   the CSR lines (Part 19) and the priv,
 *                                   pmpcfgN and pmpaddrN lines (Part 21)
 *                                   where the expected dump has them; lines
 *                                   that are not "name = value" are skipped
 *   compare text   YOURS EXPECTED   console output, byte for byte
 *   compare screen YOURS EXPECTED   screen files, pixel by pixel
 *
 * Exit status: 0 if they match, 1 if not, 2 if a file cannot be read.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FILE (1L << 20)

static const char *const ABI[32] = {
    "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2", "s0", "s1", "a0", "a1",
    "a2", "a3", "a4", "a5", "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
    "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6",
};

/*
 * The lines after x31, slots 33 and up of a dump: the CSRs of a Part 19
 * dump, then the privilege level and the PMP CSRs of a Part 21 one.
 */
#define NCSR 29
#define NSLOT (33 + NCSR)
static const char *const CSR[NCSR] = {
    "mstatus", "mie", "mip", "mtvec", "mscratch", "mepc", "mcause", "mtval",
    "priv", "pmpcfg0", "pmpcfg1", "pmpcfg2", "pmpcfg3",
    "pmpaddr0", "pmpaddr1", "pmpaddr2", "pmpaddr3", "pmpaddr4", "pmpaddr5", "pmpaddr6", "pmpaddr7",
    "pmpaddr8", "pmpaddr9", "pmpaddr10", "pmpaddr11", "pmpaddr12", "pmpaddr13", "pmpaddr14", "pmpaddr15",
};

/* Read a whole file into a new buffer (with a '\0' after it). */
static char *slurp(const char *path, long *len, int must_exist)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        if (must_exist) {
            fprintf(stderr, "compare: cannot open %s\n", path);
            exit(2);
        }
        return NULL;
    }
    char *buf = malloc(MAX_FILE + 1);
    if (buf == NULL) {
        fprintf(stderr, "compare: out of memory\n");
        exit(2);
    }
    size_t n = fread(buf, 1, MAX_FILE, f);
    fclose(f);
    buf[n] = '\0';
    *len = (long)n;
    return buf;
}

/* Register number for a name (x5, t0, fp, pc = 32), or -1. */
static int reg_number(const char *name)
{
    if (strcmp(name, "pc") == 0) return 32;
    if (strcmp(name, "fp") == 0) return 8;
    for (int i = 0; i < 32; i++)
        if (strcmp(name, ABI[i]) == 0) return i;
    if (name[0] == 'x' && isdigit((unsigned char)name[1])) {
        char *end;
        long n = strtol(name + 1, &end, 10);
        if (*end == '\0' && n >= 0 && n < 32 && !(name[1] == '0' && name[2] != '\0')) return (int)n;
    }
    return -1;
}

/* ------------------------------------------------------------ disassembly */

/* Split a buffer into lines (in place). Returns the number of lines. */
static int split_lines(char *buf, long len, char ***lines)
{
    int cap = 64, n = 0;
    char **v = malloc(sizeof *v * (size_t)cap);
    char *p = buf, *end = buf + len;
    while (p < end) {
        char *nl = memchr(p, '\n', (size_t)(end - p));
        if (nl == NULL) nl = end;
        *nl = '\0';
        if (nl > p && nl[-1] == '\r') nl[-1] = '\0';
        if (n == cap) {
            cap *= 2;
            v = realloc(v, sizeof *v * (size_t)cap);
        }
        v[n++] = p;
        p = nl + 1;
    }
    *lines = v;
    return n;
}

/*
 * The canonical form of a disassembly line: lower case, ABI names turned
 * into x numbers, hex numbers without leading zeros, one space between
 * words and none around punctuation.
 */
static void normalize(const char *in, char *out, size_t size)
{
    size_t o = 0;
    int last_word = 0; /* was the last token a word? */
    const char *p = in;
    out[0] = '\0';
    while (*p) {
        if (isspace((unsigned char)*p)) {
            p++;
            continue;
        }
        char tok[64];
        size_t t = 0;
        if (isalnum((unsigned char)*p) || *p == '_' || *p == '.') {
            while ((isalnum((unsigned char)*p) || *p == '_' || *p == '.') && t < sizeof tok - 1)
                tok[t++] = (char)tolower((unsigned char)*p++);
            tok[t] = '\0';
            int r = reg_number(tok);
            if (r >= 0 && r < 32 && strcmp(tok, "pc") != 0) {
                snprintf(tok, sizeof tok, "x%d", r);
            } else if (tok[0] == '0' && tok[1] == 'x' && tok[2] != '\0' && strspn(tok + 2, "0123456789abcdef") == strlen(tok + 2)) {
                snprintf(tok, sizeof tok, "0x%lx", strtoul(tok + 2, NULL, 16));
            }
            if (last_word && o + 1 < size) out[o++] = ' ';
            last_word = 1;
        } else {
            tok[t++] = *p++;
            tok[t] = '\0';
            last_word = 0;
        }
        for (size_t i = 0; tok[i] && o + 1 < size; i++)
            out[o++] = tok[i];
        out[o] = '\0';
    }
}

static int compare_dis(const char *yours, const char *expected)
{
    long ylen, elen;
    char *ybuf = slurp(yours, &ylen, 1), *ebuf = slurp(expected, &elen, 1);
    char **y, **e;
    int ny = split_lines(ybuf, ylen, &y), ne = split_lines(ebuf, elen, &e);
    char a[256], b[256];
    for (int i = 0; i < ne; i++) {
        if (i >= ny) {
            printf("your disassembly stops after %d line(s); the course's has %d.\n", ny, ne);
            printf("  the next line should be: %s\n", e[i]);
            return 1;
        }
        normalize(y[i], a, sizeof a);
        normalize(e[i], b, sizeof b);
        if (strcmp(a, b) != 0) {
            printf("line %d differs (address 0x%.8s):\n", i + 1, e[i]);
            printf("  yours:    %s\n", y[i]);
            printf("  expected: %s\n", e[i]);
            return 1;
        }
    }
    if (ny > ne) {
        printf("your disassembly has %d line(s); the course's has only %d. The first extra line:\n", ny, ne);
        printf("  %s\n", y[ne]);
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------ register dump */

/* A dump slot for a name: 0 to 32 as reg_number, 33 + i for CSR[i], or -1. */
static int slot_number(const char *name)
{
    for (int i = 0; i < NCSR; i++)
        if (strcmp(name, CSR[i]) == 0) return 33 + i;
    return reg_number(name);
}

/* Read every "name = value" (or "name: value") in text. seen[] marks what was found. */
static void parse_dump(const char *text, unsigned long vals[NSLOT], int seen[NSLOT])
{
    const char *p = text;
    for (int i = 0; i < NSLOT; i++) seen[i] = 0;
    while (*p) {
        if (isalpha((unsigned char)*p) && (p == text || !isalnum((unsigned char)p[-1]))) {
            char name[16];
            size_t n = 0;
            const char *q = p;
            while (isalnum((unsigned char)*q) && n < sizeof name - 1)
                name[n++] = (char)tolower((unsigned char)*q++);
            name[n] = '\0';
            int r = slot_number(name);
            while (*q == ' ' || *q == '\t') q++;
            if (r >= 0 && (*q == '=' || *q == ':')) {
                q++;
                while (*q == ' ' || *q == '\t') q++;
                char *end;
                long long v = strtoll(q, &end, 0); /* 0x... hex, or decimal */
                if (end != q) {
                    vals[r] = (unsigned long)((unsigned long long)v & 0xffffffffull);
                    seen[r] = 1;
                    p = end;
                    continue;
                }
            }
            p = q > p ? q : p + 1;
            continue;
        }
        p++;
    }
}

static void reg_label(int r, char *buf, size_t size)
{
    if (r == 32) snprintf(buf, size, "pc");
    else if (r > 32) snprintf(buf, size, "%s", CSR[r - 33]);
    else snprintf(buf, size, "x%d (%s)", r, ABI[r]);
}

static int compare_dump(const char *yours, const char *expected)
{
    long ylen, elen;
    char *ybuf = slurp(yours, &ylen, 1), *ebuf = slurp(expected, &elen, 1);
    unsigned long yv[NSLOT], ev[NSLOT];
    int ys[NSLOT], es[NSLOT], found = 0, bad = 0;
    parse_dump(ybuf, yv, ys);
    parse_dump(ebuf, ev, es);
    for (int r = 0; r < 33; r++) found += ys[r];
    if (found == 0) {
        printf("your emulator printed no register dump with -r: a line \"pc = 0x...\", then \"x0 = 0x...\" to \"x31 = 0x...\".\n");
        return 1;
    }
    char label[24];
    /* The PC first: if it is wrong, the program stopped in another place.
       Then x0 to x31, then the CSRs and Part 21 lines the expected dump has. */
    for (int k = 0; k < NSLOT; k++) {
        int r = k == 0 ? 32 : k <= 32 ? k - 1 : k;
        if (!es[r]) continue;
        reg_label(r, label, sizeof label);
        if (!ys[r]) {
            if (bad++ < 12) printf("%-10s missing from your dump (expected 0x%08lx)\n", label, ev[r]);
        } else if (yv[r] != ev[r]) {
            if (bad++ < 12) printf("%-10s yours 0x%08lx, expected 0x%08lx\n", label, yv[r], ev[r]);
        }
    }
    if (bad > 12) printf("... and %d more\n", bad - 12);
    return bad ? 1 : 0;
}

/* ------------------------------------------------------------ console */

/* Print one line of console text, with unusual bytes made visible. */
static void show_line(const char *label, const char *buf, long len, long at)
{
    long start = at, end = at;
    while (start > 0 && buf[start - 1] != '\n') start--;
    while (end < len && buf[end] != '\n') end++;
    printf("  %s\"", label);
    for (long i = start; i < end && i < start + 70; i++) {
        unsigned char ch = (unsigned char)buf[i];
        if (ch == '"' || ch == '\\') printf("\\%c", ch);
        else if (ch >= 32 && ch < 127) putchar(ch);
        else printf("\\x%02x", ch);
    }
    printf("\"%s\n", end < len ? "" : " (no newline after it)");
}

static int compare_text(const char *yours, const char *expected)
{
    long ylen, elen;
    char *y = slurp(yours, &ylen, 1), *e = slurp(expected, &elen, 1);
    if (ylen == elen && memcmp(y, e, (size_t)ylen) == 0) return 0;
    long i = 0, line = 1;
    while (i < ylen && i < elen && y[i] == e[i]) {
        if (y[i] == '\n') line++;
        i++;
    }
    if (elen == 0) {
        printf("the console should stay empty, but your emulator printed %ld byte(s):\n", ylen);
        show_line("yours:    ", y, ylen, 0);
        return 1;
    }
    if (ylen == 0) {
        printf("your emulator printed nothing on the console; it should print %ld byte(s):\n", elen);
        show_line("expected: ", e, elen, 0);
        return 1;
    }
    printf("the console output differs at byte %ld, on line %ld:\n", i, line);
    if (i < ylen) show_line("yours:    ", y, ylen, i);
    else printf("  yours:    (it stops here)\n");
    if (i < elen) show_line("expected: ", e, elen, i);
    else printf("  expected: (nothing more)\n");
    return 1;
}

/* ------------------------------------------------------------ screen */

static int compare_screen(const char *yours, const char *expected)
{
    long ylen, elen;
    char *y = slurp(yours, &ylen, 0), *e = slurp(expected, &elen, 1);
    if (y == NULL) {
        printf("your emulator did not write the screen file (the third file name on the command line).\n");
        return 1;
    }
    if (ylen != 4096) {
        printf("your screen file is %ld bytes; it should be 4096 (32 x 32 pixels, 4 bytes each).\n", ylen);
        return 1;
    }
    int diff = 0, first = -1;
    for (int p = 0; p < 1024; p++) {
        if (memcmp(y + 4 * p, e + 4 * p, 4) != 0) {
            if (first < 0) first = p;
            diff++;
        }
    }
    if (diff == 0) return 0;
    const unsigned char *yu = (const unsigned char *)y + 4 * first, *eu = (const unsigned char *)e + 4 * first;
    unsigned long yc = yu[0] | (unsigned long)yu[1] << 8 | (unsigned long)yu[2] << 16 | (unsigned long)yu[3] << 24;
    unsigned long ec = eu[0] | (unsigned long)eu[1] << 8 | (unsigned long)eu[2] << 16 | (unsigned long)eu[3] << 24;
    printf("%d of the 1024 pixels differ. The first is (x %d, y %d): yours 0x%08lx, expected 0x%08lx.\n",
           diff, first % 32, first / 32, yc, ec);
    return 1;
}

int main(int argc, char *argv[])
{
    if (argc == 4 && strcmp(argv[1], "dis") == 0) return compare_dis(argv[2], argv[3]);
    if (argc == 4 && strcmp(argv[1], "dump") == 0) return compare_dump(argv[2], argv[3]);
    if (argc == 4 && strcmp(argv[1], "text") == 0) return compare_text(argv[2], argv[3]);
    if (argc == 4 && strcmp(argv[1], "screen") == 0) return compare_screen(argv[2], argv[3]);
    fprintf(stderr, "usage: compare dis|dump|text|screen YOURS EXPECTED\n");
    return 2;
}
