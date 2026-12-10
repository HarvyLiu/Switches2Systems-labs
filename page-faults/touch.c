/* touch.c: asks for 100 MiB, then writes one byte in every page of it, and
   counts this process's page faults with getrusage before and after. */
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <unistd.h>

/* Page faults so far that the kernel fixed without reading storage. */
static long faults(void) {
    struct rusage u;
    getrusage(RUSAGE_SELF, &u);
    return u.ru_minflt;
}

int main(void) {
    long page = sysconf(_SC_PAGESIZE);
    size_t size = 100 * 1024 * 1024;

    long start = faults();
    char *p = malloc(size);
    if (p == NULL) {
        perror("malloc");
        return 1;
    }
    long got = faults();
    for (size_t i = 0; i < size; i += (size_t)page) {
        p[i] = 1;
    }
    long done = faults();

    printf("page size: %ld bytes\n", page);
    printf("page faults during malloc: %ld\n", got - start);
    printf("page faults while touching %zu pages: %ld\n", size / (size_t)page, done - got);
    free(p);
    return 0;
}
