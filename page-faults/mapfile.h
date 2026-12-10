/* mapfile.h: map a whole file into memory, read-only. */
#ifndef MAPFILE_H
#define MAPFILE_H

#include <stddef.h>

/* Map the file at path into memory, read-only. On success, set *size to its
   length in bytes and return the address of its first byte. Leave no file
   descriptor open, on success or on failure. On failure (no such file, an empty file, or
   mmap fails), print one line to stderr that starts with the path and a
   colon, and return NULL. */
const unsigned char *map_file(const char *path, size_t *size);

/* Undo map_file. */
void unmap_file(const unsigned char *data, size_t size);

#endif
