/*
 * program.c: the function table, the natives and the opcode names
 * (given). s2walk uses the natives; s2vm uses all of it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vm.h"

const char *const op_names[OP_COUNT] = {
    [OP_CONSTANT] = "CONSTANT", [OP_GET_LOCAL] = "GET_LOCAL", [OP_SET_LOCAL] = "SET_LOCAL",
    [OP_POP] = "POP", [OP_NEG] = "NEG", [OP_BITNOT] = "BITNOT", [OP_NOT] = "NOT",
    [OP_ADD] = "ADD", [OP_SUB] = "SUB", [OP_MUL] = "MUL", [OP_DIV] = "DIV", [OP_REM] = "REM",
    [OP_LT] = "LT", [OP_LE] = "LE", [OP_GT] = "GT", [OP_GE] = "GE", [OP_EQ] = "EQ", [OP_NE] = "NE",
    [OP_JUMP] = "JUMP", [OP_JUMP_IF_FALSE] = "JUMP_IF_FALSE", [OP_LOOP] = "LOOP",
    [OP_CALL] = "CALL", [OP_RETURN] = "RETURN",
};

Function *add_function(Program *p, const char *name, int arity)
{
    if (p->count == p->capacity) {
        p->capacity = p->capacity < 8 ? 8 : 2 * p->capacity;
        p->items = realloc(p->items, (size_t)p->capacity * sizeof *p->items);
        if (!p->items) {
            fprintf(stderr, "out of memory\n");
            exit(2);
        }
    }
    Function *f = &p->items[p->count++];
    memset(f, 0, sizeof *f);
    snprintf(f->name, sizeof f->name, "%s", name);
    f->arity = arity;
    return f;
}

int find_function(const Program *p, const char *name)
{
    for (int i = 0; i < p->count; i++)
        if (strcmp(p->items[i].name, name) == 0)
            return i;
    return -1;
}

/* The two functions the test programs take from tests/rt in Part 37.
   putchar prints a byte. sp_aligned asks whether sp is a multiple of 16;
   a tree-walker and a VM have no sp, so it answers 1. */
static int32_t native_putchar(int32_t *args)
{
    putchar((unsigned char)args[0]);
    return args[0];
}

static int32_t native_sp_aligned(int32_t *args)
{
    (void)args;
    return 1;
}

static const struct {
    const char *name;
    int arity;
    Native fn;
} natives[] = {
    { "putchar", 1, native_putchar },
    { "sp_aligned", 0, native_sp_aligned },
};

Native find_native(const char *name, int *arity)
{
    for (size_t i = 0; i < sizeof natives / sizeof natives[0]; i++)
        if (strcmp(natives[i].name, name) == 0) {
            if (arity)
                *arity = natives[i].arity;
            return natives[i].fn;
        }
    return NULL;
}

void link_natives(Program *p)
{
    for (int i = 0; i < p->count; i++) {
        Function *f = &p->items[i];
        if (f->chunk.count == 0 && !f->native)
            f->native = find_native(f->name, NULL);
    }
}
