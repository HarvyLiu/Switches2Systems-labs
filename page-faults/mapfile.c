/* mapfile.c: map a file into memory with mmap. You write map_file. */
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "mapfile.h"

/* Write map_file, in this order:
     1. open the file read-only (O_RDONLY); on -1, perror(path) and return NULL;
     2. fstat(fd, &st) for its length, st.st_size; on -1, perror(path),
        close the file and return NULL;
     3. an empty file cannot be mapped (mmap with length 0 fails): print
        "<path>: empty file" to stderr, close it and return NULL;
     4. p = mmap(NULL, length, PROT_READ, MAP_PRIVATE, fd, 0);
     5. close(fd);
     6. if p is MAP_FAILED, perror(path) and return NULL;
     7. set *size and return p. */
const unsigned char *map_file(const char *path, size_t *size) {
    (void)path;
    (void)size;
    return NULL; /* TODO */
}

void unmap_file(const unsigned char *data, size_t size) {
    munmap((void *)data, size);
}
