/* test_snake: checks game_load, game_step, food_random and game_free, one
 * checkpoint at a time. One line per check: PASS or FAIL with the reason.
 * Built with AddressSanitizer and UBSan, so a bad memory access stops the
 * run with a report, and a leak is reported when the program exits.
 *
 * The food checks seed rand with a fixed number. They expect the numbers
 * glibc gives on Ubuntu 24.04, which is what the course pins; another C
 * library may choose other numbers for the same seed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snake.h"

static int failures = 0;

static void check(const char *name, int ok, const char *why) {
    if (ok) {
        printf("PASS  %s\n", name);
    } else {
        printf("FAIL  %s: %s\n", name, why);
        failures++;
    }
}

/* Load boards/<file>. Reports a failed load as a failed check. */
static struct game *open_board(const char *file) {
    char path[128];
    char name[160];
    char why[160];
    snprintf(path, sizeof path, "boards/%s", file);
    snprintf(name, sizeof name, "load %s", file);
    const char *err = NULL;
    struct game *g = game_load(path, &err);
    snprintf(why, sizeof why, "game_load returned NULL (%s)", err != NULL ? err : "no message");
    check(name, g != NULL, why);
    return g;
}

/* A board that game_load must refuse, with a message, and not leak. */
static void refuses(const char *file) {
    char path[128];
    char name[160];
    snprintf(path, sizeof path, "boards/%s", file);
    snprintf(name, sizeof name, "load %s is refused", file);
    const char *err = NULL;
    struct game *g = game_load(path, &err);
    check(name, g == NULL && err != NULL, "expected NULL and an error message");
    game_free(g);
}

/* Food callbacks for the tests. */
static int calls = 0;
static void no_food(struct game *g) {
    (void)g;
    calls++;
}
static void food_last(struct game *g) { /* food on the last empty cell */
    calls++;
    for (int i = g->rows * g->cols - 1; i >= 0; i--) {
        if (g->cells[i] == EMPTY) {
            g->cells[i] = FOOD;
            return;
        }
    }
}

static int count(const struct game *g, char ch) {
    int n = 0;
    for (int i = 0; i < g->rows * g->cols; i++) n += g->cells[i] == ch;
    return n;
}

/* The (row, col) of the first FOOD, or -1, -1. */
static struct point find_food(const struct game *g) {
    for (int i = 0; i < g->rows * g->cols; i++) {
        if (g->cells[i] == FOOD) return (struct point){i / g->cols, i % g->cols};
    }
    return (struct point){-1, -1};
}

static void step_all(struct game *g, const char *moves) {
    for (; *moves != '\0'; moves++) game_step(g, *moves);
}

static void checkpoint1(void) {
    puts("-- checkpoint 1: game_load");
    struct game *g = open_board("tiny.txt");
    int loaded = g != NULL;
    if (g != NULL) {
        check("tiny.txt is 4 rows by 6 columns", g->rows == 4 && g->cols == 6, "wrong rows or cols");
        check("the cells are the file's characters, row by row",
              memcmp(g->cells, "######" "#@...#" "#....#" "######", 24) == 0,
              "cells does not hold the 24 characters of the file");
        check("the snake is one point, at row 1, column 1",
              g->len == 1 && g->body != NULL && g->body[0].row == 1 && g->body[0].col == 1,
              "len must be 1 and body[0] must be (1, 1)");
        check("cap is 2 and the status is PLAYING", g->cap == 2 && g->status == PLAYING,
              "cap must be 2 and status PLAYING");
        check("add_food is food_random", g->add_food == food_random, "set g->add_food = food_random");
    }
    game_free(g);
    if (loaded) { /* a stub that always returns NULL would pass these for the wrong reason */
        refuses("nosuch.txt");
        refuses("ragged.txt");
        refuses("nohead.txt");
        refuses("twoheads.txt");
        refuses("badchar.txt");
    }
}

static void checkpoint2(void) {
    puts("-- checkpoint 2: game_step moves the snake");
    struct game *g = open_board("tiny.txt");
    if (g != NULL) {
        game_step(g, 'R');
        check("R moves the head one column right",
              g->body[0].row == 1 && g->body[0].col == 2 && g->len == 1, "the head should be at (1, 2)");
        check("the board shows it: old cell empty, new cell @",
              CELL(g, 1, 1) == EMPTY && CELL(g, 1, 2) == HEAD, "update g->cells too");
        game_step(g, 'D');
        check("D moves down", g->body[0].row == 2 && g->body[0].col == 2, "the head should be at (2, 2)");
        game_step(g, 'x');
        check("an unknown letter does nothing",
              g->body[0].row == 2 && g->body[0].col == 2 && g->status == PLAYING, "ignore letters other than UDLR");
        game_step(g, 'D');
        check("a wall ends the game", g->status == DEAD, "row 3 is a wall: the status should be DEAD");
        game_step(g, 'U');
        check("a dead game does not move", g->body[0].row == 2 && g->body[0].col == 2, "return early when not PLAYING");
    }
    game_free(g);

    g = open_board("open.txt");
    if (g != NULL) {
        game_step(g, 'U');
        check("the edge of the board ends the game", g->status == DEAD, "test the row and column before reading a cell");
    }
    game_free(g);
}

static void checkpoint3(void) {
    puts("-- checkpoint 3: food and growth");
    struct game *g = open_board("tiny.txt");
    if (g != NULL) {
        srand(1);
        food_random(g);
        struct point f = find_food(g);
        check("food_random puts exactly one FOOD on an empty cell",
              count(g, FOOD) == 1 && count(g, EMPTY) == 6 && CELL(g, 1, 1) == HEAD,
              "expected one * and the @ untouched");
        check("srand(1) puts the food at row 1, column 3 (glibc on Ubuntu 24.04)",
              f.row == 1 && f.col == 3, "the food is somewhere else: is it rand() % empty, counting empty cells from 0?");
    }
    game_free(g);

    g = open_board("full.txt");
    if (g != NULL) {
        food_random(g);
        check("no empty cell: the game is WON and no FOOD is placed", g->status == WON && count(g, FOOD) == 0,
              "with no empty cell the status must become WON");
    }
    game_free(g);

    struct game *a = open_board("room.txt");
    struct game *b = open_board("room.txt");
    if (a != NULL && b != NULL) {
        srand(7);
        food_random(a);
        srand(7);
        food_random(b);
        check("the same seed puts the food in the same place", memcmp(a->cells, b->cells, 48) == 0,
              "two games seeded with 7 should match");
    }
    game_free(a);
    game_free(b);

    g = open_board("tiny.txt");
    if (g != NULL) {
        g->add_food = food_last;
        calls = 0;
        CELL(g, 1, 2) = FOOD;
        game_step(g, 'R');
        check("eating grows the snake by one",
              g->len == 2 && g->body[0].row == 1 && g->body[0].col == 2 && g->body[1].row == 1 && g->body[1].col == 1,
              "after eating, len is 2: the head at (1, 2) and the old head at (1, 1)");
        check("the old head cell becomes BODY", CELL(g, 1, 1) == BODY && CELL(g, 1, 2) == HEAD, "update the cells");
        check("add_food is called once, through the pointer", calls == 1, "call g->add_food(g) after growing");
        check("the callback's food is on the board", CELL(g, 2, 4) == FOOD, "food_last should have put FOOD at (2, 4)");
        game_step(g, 'R');
        check("a move that does not eat keeps the length and frees the tail",
              g->len == 2 && CELL(g, 1, 1) == EMPTY && CELL(g, 1, 2) == BODY && CELL(g, 1, 3) == HEAD,
              "the tail's cell must become EMPTY");
    }
    game_free(g);

    g = open_board("long.txt");
    if (g != NULL) {
        g->add_food = no_food;
        for (int i = 1; i <= 6; i++) {
            CELL(g, 1, 1 + i) = FOOD;
            game_step(g, 'R');
        }
        check("six meals make a snake of length 7", g->len == 7 && g->status == PLAYING, "len should be 7");
        check("body has room for all 7 points", g->cap >= 7, "double cap with realloc when len == cap");
        check("the head is at (1, 7) and the tail at (1, 1)",
              g->body[0].col == 7 && g->body[6].col == 1 && g->body[6].row == 1, "body[0] is the head, body[len - 1] the tail");
        check("the board shows one @ and six o", count(g, HEAD) == 1 && count(g, BODY) == 6, "update the cells on every step");
    }
    game_free(g);

    g = open_board("room.txt");
    if (g != NULL) {
        g->add_food = no_food;
        CELL(g, 1, 2) = FOOD;
        game_step(g, 'R');
        CELL(g, 1, 3) = FOOD;
        game_step(g, 'R');
        CELL(g, 2, 3) = FOOD;
        game_step(g, 'D');
        CELL(g, 3, 3) = FOOD;
        game_step(g, 'D');
        step_all(g, "LU");
        check("a snake of length 5 can still turn", g->len == 5 && g->status == PLAYING, "len 5 and PLAYING after LU");
        game_step(g, 'R');
        check("running into its own body ends the game", g->status == DEAD, "the cell to the right is BODY");
    }
    game_free(g);
}

static void checkpoint4(void) {
    puts("-- checkpoint 4: game_free");
    game_free(NULL);
    check("game_free(NULL) does nothing", 1, "");
    puts("(a report about memory still in use at exit, if any, comes after the summary)");
}

int main(void) {
    checkpoint1();
    checkpoint2();
    checkpoint3();
    checkpoint4();
    if (failures == 0) printf("All tests passed.\n");
    return failures == 0 ? 0 : 1;
}
