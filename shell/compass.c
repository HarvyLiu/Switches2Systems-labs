/* The compass for the shell chapter's scavenger hunt.
 * It only works when you run it from inside hunt/attic. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void) {
    char here[4096];
    /* the secret word, with every letter moved one place along */
    const char hidden[] = "mboufso";
    const char *place = "/hunt/attic";

    if (getcwd(here, sizeof here) == NULL) {
        printf("The compass cannot tell where it is.\n");
        return 0;
    }
    size_t n = strlen(here), m = strlen(place);
    if (n < m || strcmp(here + n - m, place) != 0) {
        printf("The needle spins. You are in %s\n", here);
        printf("The compass only works in the attic (hunt/attic).\n");
        return 0;
    }
    printf("The needle points at a loose floorboard. Under it is a note:\n");
    printf("The secret word is: ");
    for (size_t i = 0; hidden[i] != '\0'; i++)
        putchar(hidden[i] - 1);
    printf("\nWrite it into answer.txt in the lab folder, then run make test.\n");
    return 0;
}
