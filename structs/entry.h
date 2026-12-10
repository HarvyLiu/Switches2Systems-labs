/* entry.h: one row of a small catalog. */
#ifndef ENTRY_H
#define ENTRY_H

struct entry {
    char kind;
    const char *name;
    short year;
    int id;
    char active;
};

#endif
