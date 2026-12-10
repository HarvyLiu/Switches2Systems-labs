/*
 * symtab.c (yours, 36.1, checkpoint 1): the symbol table. Each label keeps
 * its address and the line it was defined on, so that a second definition
 * can name the first. README.md, "Checkpoint 1", has the rules.
 *
 * An array of structs is enough (at most MAX_SYMS labels). If you build a
 * linked list on the heap instead, print_symbols must still print the
 * labels in the order they were defined.
 */
#include <string.h>
#include "s2as.h"

/* TODO symbols: your table goes here. */

/*
 * TODO symbols: add name with its address and line. If name is already in
 * the table, call error_at(line, ...) (say on which line it was defined
 * first) and return -1; also -1 after error_at when the table is full.
 * Otherwise return 0.
 */
int define_label(const char *name, uint32_t addr, int line)
{
    (void)name;
    (void)addr;
    (void)line;
    todo("define_label() in symtab.c (36.1)");
    return -1;
}

/* TODO symbols: 1 and the address in *addr if name is defined, else 0. */
int find_label(const char *name, uint32_t *addr)
{
    (void)name;
    (void)addr;
    todo("find_label() in symtab.c (36.1)");
    return 0;
}

/* TODO symbols: one line per label, in the order they were defined:
   printf("%08x %s\n", address, name). */
void print_symbols(void)
{
    todo("print_symbols() in symtab.c (36.1)");
}
