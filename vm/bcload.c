/*
 * bcload.c: read a hand-written bytecode file (.bc) into a Program
 * (given). It builds each chunk with your chunk.c (write_chunk and
 * add_constant), so s2vm -d FILE.bc shows what your disassembler makes of
 * it, and s2vm FILE.bc runs it on your VM.
 *
 * The format, one item per line; a ';' starts a comment that runs to the
 * end of the line:
 *
 *   function NAME ARITY SLOTS   starts a function: its name, how many
 *                               parameters it has, how many slots in all
 *   NAME:                       a label: the offset of the next instruction
 *   OPCODE                      an instruction with no operand: POP, ADD,
 *                               RETURN, ... (the names of vm.h, without OP_)
 *   CONSTANT N                  N is the value (-2147483648 .. 2147483647);
 *                               the loader puts it into the constant pool
 *                               and writes its index
 *   GET_LOCAL S, SET_LOCAL S    S is a slot of this function (0 .. SLOTS-1)
 *   JUMP L, JUMP_IF_FALSE L     L is a label further down in this function
 *   LOOP L                      L is a label further up (or this line's own)
 *   CALL NAME                   a function of this file, or a native
 *                               (putchar, sp_aligned)
 *
 * A line may hold several instructions, one after another
 * ("CONSTANT 2  CONSTANT 3  ADD"): their bytes all get that line.
 *
 * The loader reads the file twice, as your assembler did (two-pass
 * assembly): the first pass finds where every label and function is, so
 * that the second can write each jump's distance, even to a label that
 * comes later. The functions get the indexes 0, 1, 2, ... in the order
 * they appear; a native that the file calls comes after them, in the order
 * of its first CALL. The line of each byte (for the disassembler) is its
 * line in the .bc file. A mistake prints "FILE:LINE: error: ..." and exits
 * with status 1.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"
#include "vm.h"

#define WORD 64
#define WORDS 16    /* the most words on one line */

/* One instruction, as pass 1 found it. */
typedef struct {
    int line;
    char op[WORD];         /* its name */
    char arg[WORD];        /* its operand as written, or "" */
    int fn;                /* the function it belongs to */
    int offset;            /* its offset in that function's chunk */
} Item;

typedef struct {
    char name[WORD];
    int arity, slots, line, size;
} FnInfo;

typedef struct {
    char name[WORD];
    int fn, offset, line;
} Label;

static void *grow(void *p, int count, int *capacity, size_t size)
{
    if (count < *capacity)
        return p;
    *capacity = *capacity < 16 ? 16 : 2 * *capacity;
    p = realloc(p, (size_t)*capacity * size);
    if (!p) {
        fprintf(stderr, "out of memory\n");
        exit(2);
    }
    return p;
}

/* Split one line (its comment already cut off) into words. */
static int split(char *s, int line, char words[WORDS][WORD])
{
    int n = 0;
    for (;;) {
        while (isspace((unsigned char)*s))
            s++;
        if (!*s)
            return n;
        if (n == WORDS)
            error_at(line, "more than %d words on one line", WORDS);
        int len = 0;
        while (*s && !isspace((unsigned char)*s)) {
            if (len == WORD - 1)
                error_at(line, "a word longer than %d characters", WORD - 1);
            words[n][len++] = *s++;
        }
        words[n][len] = '\0';
        n++;
    }
}

static int opcode(const char *w)
{
    for (int op = 0; op < OP_COUNT; op++)
        if (strcmp(op_names[op], w) == 0)
            return op;
    return -1;
}

/* How many operand bytes the instruction has. */
static int operand_bytes(int op)
{
    switch (op) {
    case OP_CONSTANT: case OP_GET_LOCAL: case OP_SET_LOCAL: case OP_CALL:
        return 1;
    case OP_JUMP: case OP_JUMP_IF_FALSE: case OP_LOOP:
        return 2;
    default:
        return 0;
    }
}

static int is_name(const char *w)
{
    if (!isalpha((unsigned char)*w) && *w != '_')
        return 0;
    for (; *w; w++)
        if (!isalnum((unsigned char)*w) && *w != '_')
            return 0;
    return 1;
}

/* A whole decimal number in [lo, hi], or report what is wrong. */
static long long number(const char *w, long long lo, long long hi, int line, const char *what)
{
    const char *s = w;
    if (*s == '-')
        s++;
    if (!isdigit((unsigned char)*s))
        error_at(line, "%s must be a number, not '%s'", what, w);
    for (const char *t = s; *t; t++)
        if (!isdigit((unsigned char)*t))
            error_at(line, "%s must be a number, not '%s'", what, w);
    if (strlen(s) > 11)
        error_at(line, "%s %s is out of range (%lld .. %lld)", what, w, lo, hi);
    long long v = strtoll(w, NULL, 10);
    if (v < lo || v > hi)
        error_at(line, "%s %s is out of range (%lld .. %lld)", what, w, lo, hi);
    return v;
}

void bc_load(const char *path, Program *out)
{
    char *text = read_file(path);
    Item *items = NULL;
    FnInfo *fns = NULL;
    Label *labels = NULL;
    int nitems = 0, citems = 0, nfns = 0, cfns = 0, nlabels = 0, clabels = 0;

    /* Pass 1: every line; where each function and label is, and each
       instruction's offset. */
    int line = 1;
    for (char *s = text; *s; line++) {
        char *end = strchr(s, '\n');
        char *next = end ? end + 1 : s + strlen(s);
        if (end)
            *end = '\0';
        char *semi = strchr(s, ';');
        if (semi)
            *semi = '\0';
        char w[WORDS][WORD];
        int n = split(s, line, w);
        s = next;
        if (n == 0)
            continue;

        if (strcmp(w[0], "function") == 0) {
            if (n != 4)
                error_at(line, "write: function NAME ARITY SLOTS");
            if (!is_name(w[1]))
                error_at(line, "'%s' is not a name", w[1]);
            for (int i = 0; i < nfns; i++)
                if (strcmp(fns[i].name, w[1]) == 0)
                    error_at(line, "function %s is defined twice (also on line %d)", w[1], fns[i].line);
            if (nfns > 0 && fns[nfns - 1].size == 0)
                error_at(fns[nfns - 1].line, "function %s has no instructions", fns[nfns - 1].name);
            fns = grow(fns, nfns, &cfns, sizeof *fns);
            FnInfo *f = &fns[nfns++];
            snprintf(f->name, WORD, "%s", w[1]);
            f->slots = (int)number(w[3], 0, 256, line, "SLOTS");
            f->arity = (int)number(w[2], 0, f->slots, line, "ARITY");
            f->line = line;
            f->size = 0;
            continue;
        }
        if (nfns == 0)
            error_at(line, "everything goes inside a function: start with 'function main 0 SLOTS'");
        FnInfo *f = &fns[nfns - 1];

        size_t len = strlen(w[0]);
        if (n == 1 && len > 1 && w[0][len - 1] == ':') {
            w[0][len - 1] = '\0';
            if (!is_name(w[0]))
                error_at(line, "'%s' is not a name for a label", w[0]);
            for (int i = 0; i < nlabels; i++)
                if (labels[i].fn == nfns - 1 && strcmp(labels[i].name, w[0]) == 0)
                    error_at(line, "label %s is already on line %d", w[0], labels[i].line);
            labels = grow(labels, nlabels, &clabels, sizeof *labels);
            Label *l = &labels[nlabels++];
            snprintf(l->name, WORD, "%s", w[0]);
            l->fn = nfns - 1;
            l->offset = f->size;
            l->line = line;
            continue;
        }

        for (int i = 0; i < n; i++) {     /* one or more instructions */
            int op = opcode(w[i]);
            if (op < 0)
                error_at(line, "'%s' is not an instruction (they are the names in vm.h, such as CONSTANT or ADD)", w[i]);
            int has_arg = operand_bytes(op) > 0;
            if (has_arg && (i + 1 == n || opcode(w[i + 1]) >= 0))
                error_at(line, "%s needs one operand", w[i]);
            items = grow(items, nitems, &citems, sizeof *items);
            Item *it = &items[nitems++];
            it->line = line;
            snprintf(it->op, WORD, "%s", w[i]);
            snprintf(it->arg, WORD, "%s", has_arg ? w[i + 1] : "");
            it->fn = nfns - 1;
            it->offset = f->size;
            f->size += 1 + operand_bytes(op);
            if (has_arg)
                i++;
        }
    }
    if (nfns == 0)
        error_at(line > 1 ? line - 1 : 1, "no function in this file");
    if (fns[nfns - 1].size == 0)
        error_at(fns[nfns - 1].line, "function %s has no instructions", fns[nfns - 1].name);

    /* The VM must never run past a function's last byte: each function
       ends with RETURN, JUMP or LOOP, and no label is after its end. */
    for (int i = 0; i < nitems; i++) {
        if (i + 1 < nitems && items[i + 1].fn == items[i].fn)
            continue;
        if (strcmp(items[i].op, "RETURN") != 0 && strcmp(items[i].op, "JUMP") != 0 && strcmp(items[i].op, "LOOP") != 0)
            error_at(items[i].line, "function %s ends with %s: the VM would run past its end (end it with RETURN)",
                     fns[items[i].fn].name, items[i].op);
    }
    for (int i = 0; i < nlabels; i++)
        if (labels[i].offset == fns[labels[i].fn].size)
            error_at(labels[i].line, "label %s is after the last instruction of function %s", labels[i].name,
                     fns[labels[i].fn].name);

    /* The function table: the file's functions, then the natives it calls. */
    *out = (Program){0};
    for (int i = 0; i < nfns; i++) {
        Function *fn = add_function(out, fns[i].name, fns[i].arity);
        fn->slots = fns[i].slots;
    }
    for (int i = 0; i < nitems; i++) {
        Item *it = &items[i];
        if (strcmp(it->op, "CALL") != 0 || find_function(out, it->arg) >= 0)
            continue;
        int arity;
        Native nat = find_native(it->arg, &arity);
        if (!nat)
            error_at(it->line, "CALL %s: no function %s in this file, and no native of that name (putchar, sp_aligned)",
                     it->arg, it->arg);
        add_function(out, it->arg, arity)->native = nat;
    }
    if (out->count > 256)
        error_at(1, "more than 256 functions: CALL's operand is one byte");

    /* Pass 2: write the bytes. */
    for (int i = 0; i < nitems; i++) {
        Item *it = &items[i];
        Function *fn = &out->items[it->fn];
        Chunk *c = &fn->chunk;
        int op = opcode(it->op);
        const char *arg = it->arg;
        write_chunk(c, (uint8_t)op, it->line);
        switch (op) {
        case OP_CONSTANT: {
            int32_t v = (int32_t)number(arg, -2147483648LL, 2147483647LL, it->line, "CONSTANT's value");
            int k = add_constant(c, v);
            if (k > 255)
                error_at(it->line, "more than 256 constants in function %s", fn->name);
            write_chunk(c, (uint8_t)k, it->line);
            break;
        }
        case OP_GET_LOCAL:
        case OP_SET_LOCAL: {
            int slot = (int)number(arg, 0, 255, it->line, "the slot");
            if (slot >= fn->slots)
                error_at(it->line, "slot %d, but function %s has %d slot(s)", slot, fn->name, fn->slots);
            write_chunk(c, (uint8_t)slot, it->line);
            break;
        }
        case OP_CALL:
            write_chunk(c, (uint8_t)find_function(out, arg), it->line);
            break;
        case OP_JUMP:
        case OP_JUMP_IF_FALSE:
        case OP_LOOP: {
            int to = -1;
            for (int j = 0; j < nlabels; j++)
                if (labels[j].fn == it->fn && strcmp(labels[j].name, arg) == 0)
                    to = labels[j].offset;
            if (to < 0)
                error_at(it->line, "no label %s in function %s", arg, fn->name);
            int after = it->offset + 3;   /* distances count from the byte after the operand */
            int dist = op == OP_LOOP ? after - to : to - after;
            if (dist < 0 && op == OP_LOOP)
                error_at(it->line, "LOOP goes back, but %s is further down (use JUMP)", arg);
            if (dist < 0)
                error_at(it->line, "%s goes forward, but %s is further up (use LOOP)", it->op, arg);
            if (dist > 65535)
                error_at(it->line, "a jump of %d bytes: the most is 65535", dist);
            write_chunk(c, (uint8_t)(dist >> 8), it->line);
            write_chunk(c, (uint8_t)dist, it->line);
            break;
        }
        default:
            break;
        }
    }
    free(items);
    free(fns);
    free(labels);
    free(text);
}
