/*
 * test_encode.c: the tests of checkpoint 2 (make test-encode). It links
 * only your encode.c and calls each encoder with the fields of a real
 * instruction from cases.txt, whose words GNU as and ld made. A wrong
 * word is printed in binary, split at the format's fields, so you can see
 * which field went to the wrong place.
 *
 *   build/test_encode tests/encode/cases.txt
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../s2as.h"

/* The starter's empty encoders call todo() (util.c, which is not linked here). */
void todo(const char *what)
{
    fprintf(stderr, "TODO: %s is not written yet\n", what);
    exit(3);
}

/* The field widths of each format, from bit 31 down to bit 0. */
static const char *widths(char fmt)
{
    switch (fmt) {
    case 'R': return "7 5 5 3 5 7";             /* funct7 rs2 rs1 funct3 rd opcode */
    case 'I': return "12 5 3 5 7";              /* imm[11:0] rs1 funct3 rd opcode */
    case 'S': return "7 5 5 3 5 7";             /* imm[11:5] rs2 rs1 funct3 imm[4:0] opcode */
    case 'B': return "1 6 5 5 3 4 1 7";         /* imm[12] imm[10:5] rs2 rs1 funct3 imm[4:1] imm[11] opcode */
    case 'U': return "20 5 7";                  /* imm[31:12] rd opcode */
    default:  return "1 10 1 8 5 7";            /* J: imm[20] imm[10:1] imm[11] imm[19:12] rd opcode */
    }
}

static void binary(char fmt, uint32_t w)
{
    const char *p = widths(fmt);
    int bit = 31;
    while (*p) {
        int n = 0;
        while (*p >= '0' && *p <= '9') n = n * 10 + (*p++ - '0');
        while (*p == ' ') p++;
        for (int i = 0; i < n; i++, bit--) putchar('0' + (int)((w >> bit) & 1));
        if (*p) putchar(' ');
    }
}

/* One number at *s (decimal or 0x hex, maybe with a minus); moves *s on. */
static long long number(const char **s)
{
    const char *p = *s;
    long long v = 0;
    int neg = 0;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '-') { neg = 1; p++; }
    if (p[0] == '0' && p[1] == 'x') {
        for (p += 2; ; p++) {
            int d = *p >= '0' && *p <= '9' ? *p - '0' : *p >= 'a' && *p <= 'f' ? *p - 'a' + 10 : -1;
            if (d < 0) break;
            v = v * 16 + d;
        }
    } else {
        while (*p >= '0' && *p <= '9') v = v * 10 + (*p++ - '0');
    }
    *s = p;
    return neg ? -v : v;
}

int main(int argc, char **argv)
{
    FILE *f = fopen(argc > 1 ? argv[1] : "tests/encode/cases.txt", "r");
    if (f == NULL) { perror("cases.txt"); return 2; }
    char line[256];
    int total = 0, wrong = 0;
    while (fgets(line, sizeof line, f) != NULL) {
        if (line[0] == '#' || line[0] == '\n')
            continue;
        /* FMT OPCODE F3 F7 RD RS1 RS2 IMM WORD source text */
        char fmt = line[0];
        const char *p = line + 1;
        uint32_t op = (uint32_t)number(&p), f3 = (uint32_t)number(&p), f7 = (uint32_t)number(&p);
        uint32_t rd = (uint32_t)number(&p), rs1 = (uint32_t)number(&p), rs2 = (uint32_t)number(&p);
        long long imm = number(&p);
        uint32_t want = (uint32_t)number(&p);
        while (*p == ' ') p++;
        char src[128];
        snprintf(src, sizeof src, "%s", p);
        src[strcspn(src, "\n")] = '\0';

        uint32_t got;
        char call[160];
        switch (fmt) {
        case 'R': got = enc_r(op, rd, f3, rs1, rs2, f7);
            snprintf(call, sizeof call, "enc_r(0x%02x, rd %u, f3 %u, rs1 %u, rs2 %u, f7 0x%02x)", op, rd, f3, rs1, rs2, f7); break;
        case 'I': got = enc_i(op, rd, f3, rs1, (int32_t)imm);
            snprintf(call, sizeof call, "enc_i(0x%02x, rd %u, f3 %u, rs1 %u, imm %lld)", op, rd, f3, rs1, imm); break;
        case 'S': got = enc_s(op, f3, rs1, rs2, (int32_t)imm);
            snprintf(call, sizeof call, "enc_s(0x%02x, f3 %u, rs1 %u, rs2 %u, imm %lld)", op, f3, rs1, rs2, imm); break;
        case 'B': got = enc_b(op, f3, rs1, rs2, (int32_t)imm);
            snprintf(call, sizeof call, "enc_b(0x%02x, f3 %u, rs1 %u, rs2 %u, imm %lld)", op, f3, rs1, rs2, imm); break;
        case 'U': got = enc_u(op, rd, (uint32_t)imm);
            snprintf(call, sizeof call, "enc_u(0x%02x, rd %u, imm20 0x%llx)", op, rd, imm); break;
        default: got = enc_j(op, rd, (int32_t)imm);
            snprintf(call, sizeof call, "enc_j(0x%02x, rd %u, imm %lld)", op, rd, imm); break;
        }
        total++;
        if (got != want) {
            if (wrong == 0) {
                printf("FAIL  encode: %s   (%s)\n", call, src);
                printf("        got  0x%08x  ", got); binary(fmt, got); printf("\n");
                printf("        want 0x%08x  ", want); binary(fmt, want); printf("\n");
            }
            wrong++;
        }
    }
    fclose(f);
    if (total == 0) { printf("FAIL  encode: no cases in the file\n"); return 1; }
    if (wrong) {
        printf("        %d of %d words are wrong (the first is above)\n", wrong, total);
        return 1;
    }
    printf("PASS  encode: %d of %d words, every format, as GNU as and ld make them\n", total, total);
    return 0;
}
