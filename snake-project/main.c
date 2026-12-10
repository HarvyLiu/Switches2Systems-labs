/* main.c: play a Snake board from the command line.
 *
 *   ./snake boards/tiny.txt            load the board, print it, read moves
 *   ./snake boards/tiny.txt 1          the same, with srand(1) and one food
 *
 * The moves come from standard input, one letter each: U D L R. Spaces and
 * new lines are skipped. The board is printed after every move. */
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include "snake.h"

static const char *status_name(enum status s) {
    switch (s) {
    case PLAYING: return "playing";
    case DEAD:    return "dead";
    case WON:     return "won";
    }
    return "?";
}

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "usage: %s board.txt [seed]\n", argv[0]);
        return 2;
    }
    const char *err = NULL;
    struct game *g = game_load(argv[1], &err);
    if (g == NULL) {
        fprintf(stderr, "%s: %s\n", argv[1], err);
        return 1;
    }
    if (argc == 3) {
        char *end;
        errno = 0;
        unsigned long seed = strtoul(argv[2], &end, 10);
        if (errno != 0 || *argv[2] == '\0' || *end != '\0') {
            fprintf(stderr, "%s: the seed must be a whole number\n", argv[2]);
            game_free(g);
            return 2;
        }
        srand((unsigned)seed);
        g->add_food(g); /* the first food, placed through the function pointer */
    }
    game_print(g, stdout);

    int ch;
    while (g->status == PLAYING && (ch = getchar()) != EOF) {
        if (isspace(ch)) continue;
        game_step(g, (char)ch);
        printf("\nmove %c: length %zu, %s\n", ch, g->len, status_name(g->status));
        game_print(g, stdout);
    }
    printf("\nfinal: length %zu, %s\n", g->len, status_name(g->status));
    game_free(g);
    return 0;
}
