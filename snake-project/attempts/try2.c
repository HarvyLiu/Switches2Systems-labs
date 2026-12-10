/* snake.c: an attempt. */
#include <stdlib.h>
#include <string.h>
#include "snake.h"

#define MAX_LINE 256

struct game *game_load(const char *path, const char **err) {
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        *err = "cannot open the file";
        return NULL;
    }
    struct game *g = calloc(1, sizeof *g);
    if (g == NULL) {
        fclose(f);
        *err = "out of memory";
        return NULL;
    }
    int heads = 0;
    char line[MAX_LINE];
    while (fgets(line, sizeof line, f) != NULL) {
        size_t n = strlen(line);
        if (n > 0 && line[n - 1] == '\n') {
            line[--n] = '\0';
        } else if (!feof(f)) {
            *err = "a row is too long";
            goto bad;
        }
        if (n == 0) continue; /* ignore blank lines */
        if (g->rows == 0) {
            g->cols = (int)n;
        } else if ((int)n != g->cols) {
            *err = "the rows are not all the same length";
            goto bad;
        }
        char *bigger = realloc(g->cells, (size_t)(g->rows + 1) * (size_t)g->cols);
        if (bigger == NULL) {
            *err = "out of memory";
            goto bad;
        }
        g->cells = bigger;
        for (int c = 0; c < g->cols; c++) {
            char ch = line[c];
            if (ch == HEAD) {
                heads++;
            } else if (ch != WALL && ch != EMPTY) {
                *err = "the board has a character other than # . and @";
                goto bad;
            }
            g->cells[g->rows * g->cols + c] = ch;
        }
        g->rows++;
    }
    fclose(f);
    f = NULL;
    if (g->rows == 0) {
        *err = "the board is empty";
        goto bad;
    }
    if (heads != 1) {
        *err = "the board needs exactly one @";
        goto bad;
    }
    g->cap = 2;
    g->len = 1;
    g->body = malloc(g->cap * sizeof *g->body);
    if (g->body == NULL) {
        *err = "out of memory";
        goto bad;
    }
    for (int r = 0; r < g->rows; r++) {
        for (int c = 0; c < g->cols; c++) {
            if (CELL(g, r, c) == HEAD) {
                g->body[0].row = r;
                g->body[0].col = c;
            }
        }
    }
    g->status = PLAYING;
    g->add_food = food_random;
    return g;

bad:
    if (f != NULL) fclose(f);
    free(g->cells);
    free(g);
    return NULL;
}

void game_step(struct game *g, char move) {
    if (g->status != PLAYING) return;
    int dr = 0, dc = 0;
    switch (move) {
    case 'U': dr = -1; break;
    case 'D': dr = 1; break;
    case 'L': dc = -1; break;
    case 'R': dc = 1; break;
    default: return;
    }
    struct point old = g->body[0];
    int r = old.row + dr;
    int c = old.col + dc;
    if (r < 0 || r >= g->rows || c < 0 || c >= g->cols) {
        g->status = DEAD;
        return;
    }
    char target = CELL(g, r, c);
    if (target == WALL || target == BODY) {
        g->status = DEAD;
        return;
    }
    int grows = (target == FOOD);
    if (grows) {
        if (g->len == g->cap) {
            struct point *bigger = realloc(g->body, 2 * g->cap * sizeof *g->body);
            if (bigger == NULL) return; /* no memory: the move simply does not happen */
            g->body = bigger;
            g->cap *= 2;
        }
        g->len++;
    } else {
        struct point tail = g->body[g->len - 1];
        CELL(g, tail.row, tail.col) = EMPTY;
    }
    /* Slide every point one place toward the tail. The old tail's place is
     * overwritten, or, when growing, the new last place is filled. */
    memmove(g->body + 1, g->body, (g->len - 1) * sizeof *g->body);
    g->body[0].row = r;
    g->body[0].col = c;
    if (g->len > 1) CELL(g, old.row, old.col) = BODY;
    CELL(g, r, c) = HEAD;
    if (grows) g->add_food(g);
}

void food_random(struct game *g) {
    int empty = 0;
    for (int i = 0; i < g->rows * g->cols; i++) {
        if (g->cells[i] == EMPTY) empty++;
    }
    if (empty == 0) {
        g->status = WON;
        return;
    }
    int pick = rand() % empty; /* the pick-th empty cell, counting from 0 */
    for (int i = 0; i < g->rows * g->cols; i++) {
        if (g->cells[i] != EMPTY) continue;
        if (pick == 0) {
            g->cells[i] = FOOD;
            return;
        }
        pick--;
    }
}

void game_free(struct game *g) {
    if (g == NULL) return;
    free(g->cells);
    free(g);
}

void game_print(const struct game *g, FILE *out) {
    for (int r = 0; r < g->rows; r++) {
        fwrite(&g->cells[r * g->cols], 1, (size_t)g->cols, out);
        fputc('\n', out);
    }
}
