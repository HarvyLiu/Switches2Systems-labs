/* snake.c: the Snake game. Four functions are yours to write, one checkpoint
 * at a time. Read snake.h first: it says what each function must do. */
#include <stdlib.h>
#include <string.h>
#include "snake.h"

/* Checkpoint 1. Hints: fopen, fgets into a char line[256], strip the \n,
 * grow g->cells by one row with realloc each time a row is read, count the
 * @ signs, and close the file on every path out. */
struct game *game_load(const char *path, const char **err) {
    (void)path;
    *err = "game_load is not written yet";
    return NULL;
}

/* Checkpoint 2: moving, walls, the edge and the body.
 * Checkpoint 3: growing when the new cell holds FOOD (double g->cap with
 * realloc when it is full), then call g->add_food(g). */
void game_step(struct game *g, char move) {
    (void)g;
    (void)move;
}

/* Checkpoint 3. Count the EMPTY cells; if there are none, the game is WON.
 * Otherwise pick = rand() % empty, and make the pick-th empty cell FOOD. */
void food_random(struct game *g) {
    (void)g;
}

/* Checkpoint 4. This frees only the struct itself. What else did game_load
 * allocate? */
void game_free(struct game *g) {
    free(g);
}

/* Provided. */
void game_print(const struct game *g, FILE *out) {
    for (int r = 0; r < g->rows; r++) {
        fwrite(&g->cells[r * g->cols], 1, (size_t)g->cols, out);
        fputc('\n', out);
    }
}
