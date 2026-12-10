/* snake.h: the types and functions of the Snake project. */
#ifndef SNAKE_H
#define SNAKE_H

#include <stddef.h>
#include <stdio.h>

enum status { PLAYING, DEAD, WON };

struct point {
    int row;
    int col;
};

struct game; /* declared first, because food_fn mentions it */

/* The kind of function that puts one piece of food on the board. */
typedef void (*food_fn)(struct game *g);

struct game {
    int rows;
    int cols;
    char *cells;         /* rows * cols characters, row by row: cell (r, c) is cells[r * cols + c] */
    struct point *body;  /* the snake, head first: body[0] is the head */
    size_t len;          /* how many points of body are in use */
    size_t cap;          /* how many points body has room for */
    enum status status;
    food_fn add_food;    /* called after the snake eats; game_load sets it to food_random */
};

/* The cell characters. */
#define WALL  '#'
#define EMPTY '.'
#define HEAD  '@'
#define BODY  'o'
#define FOOD  '*'

#define CELL(g, r, c) ((g)->cells[(r) * (g)->cols + (c)])

/* Checkpoint 1. Read the board in the file at path: one text line per row,
 * made of # . and a single @. On success, return a new game on the heap
 * with len 1, cap 2, status PLAYING and add_food set to food_random. On
 * failure, return NULL and set *err to a short message (a string literal).
 * Nothing may stay allocated after a failure. */
struct game *game_load(const char *path, const char **err);

/* Checkpoints 2 and 3. Move the snake one cell: 'U', 'D', 'L' or 'R'.
 * Any other character does nothing, and so does a game that is not PLAYING.
 * A wall, the edge of the board or the snake's own body ends the game (DEAD).
 * An ordinary move keeps the length. Moving onto FOOD grows the snake by one
 * (the tail stays where it is) and then calls g->add_food(g). */
void game_step(struct game *g, char move);

/* Checkpoint 3. Put one FOOD on a randomly chosen EMPTY cell. Count the EMPTY
 * cells, call rand() once, take pick = rand() % count, and use the pick-th
 * EMPTY cell, counting from 0, row by row. If no cell is empty, set the
 * status to WON instead and do not call rand(). */
void food_random(struct game *g);

/* Checkpoint 4. Give back everything the game owns. NULL is allowed. */
void game_free(struct game *g);

/* Provided. Print the board, one line per row. */
void game_print(const struct game *g, FILE *out);

#endif
