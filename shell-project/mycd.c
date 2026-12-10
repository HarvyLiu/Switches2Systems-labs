/*
 * mycd.c: a cd that is a separate program. It changes its own working
 * directory and prints it. Run it, then run pwd, and see whose directory
 * changed.
 */
#include <stdio.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    char here[4096];
    if (argc != 2) {
        fprintf(stderr, "usage: ./mycd DIR\n");
        return 2;
    }
    if (chdir(argv[1]) != 0) {
        perror(argv[1]);
        return 1;
    }
    if (getcwd(here, sizeof here) == NULL) {
        perror("getcwd");
        return 1;
    }
    printf("mycd: now in %s\n", here);
    return 0;
}
