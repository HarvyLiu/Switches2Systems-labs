/* dl.c: load libgreet.so.1 while the program runs, with dlopen (given). */
#include <dlfcn.h>
#include <stdio.h>

int main(void) {
    void *h = dlopen("./libgreet.so.1", RTLD_NOW);
    if (h == NULL) {
        printf("dlopen: %s\n", dlerror());
        return 1;
    }
    void (*g)(const char *) = (void (*)(const char *))dlsym(h, "greet");
    int *count = dlsym(h, "greet_count");
    g("dlopen");
    printf("greet_count is %d\n", *count);
    dlclose(h);
    return 0;
}
