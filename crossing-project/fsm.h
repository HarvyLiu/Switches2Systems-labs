/*
 * fsm.h: the pedestrian crossing as a state table, with the request latch.
 * Pure logic: no registers, so tests/test_fsm.c can test it on your own
 * computer. crossing.c runs it on the board, one tick every 10 ms.
 *
 * The lamps are on LEDs 0-5 (the crossing layout on the page): three for
 * the cars, two for the people crossing, and LED5, which is lit while a
 * request is waiting.
 */
#ifndef FSM_H
#define FSM_H

#include <stdint.h>

#define CAR_RED      (1u << 0)   /* LED0 */
#define CAR_AMBER    (1u << 1)   /* LED1 */
#define CAR_GREEN    (1u << 2)   /* LED2 */
#define WALK_RED     (1u << 3)   /* LED3: people wait */
#define WALK_GREEN   (1u << 4)   /* LED4: people cross */
#define REQUEST_LAMP (1u << 5)   /* LED5: someone pressed; the walk is coming */
#define LAMPS        0x3Fu       /* LEDs 0-5 */

/* One tick of the timer interrupt: 10 ms (10,000 us of board time). */
#define TICK_US 10000u
#define TICK_MS 10u

/* The states, numbered as in Part 4: red 00, red and amber 01, green 10,
 * amber 11. In red, the people cross. */
enum { RED, RED_AMBER, GREEN, AMBER, NUM_STATES };

/* One row of the table: what to show, for how many ticks at least, where to
 * go next, and a name for the log. next[0] is the next state when no
 * request is waiting, next[1] when one is. */
struct state {
  uint32_t lamps;     /* the LEDs to light (CAR_... and WALK_... bits) */
  uint32_t ticks;     /* how long to stay, in 10 ms ticks */
  uint8_t next[2];    /* the next state: [0] no request, [1] a request waits */
  const char *name;   /* the state in words, for the UART log */
};

/* The table, one row per state, in enum order (fsm.c). */
extern const struct state fsm[NUM_STATES];

/* The state after state s, when request is 0 (nobody waiting) or 1. */
uint32_t next_state(uint32_t s, uint32_t request);

/*
 * The whole crossing: everything the tick, the button and main share.
 * crossing.c keeps one in a volatile variable, because the interrupt
 * handlers change it while main runs.
 */
struct crossing {
  uint32_t state;     /* RED, RED_AMBER, GREEN or AMBER */
  uint32_t now;       /* ticks since crossing_start() */
  uint32_t entered;   /* the value of now when state began */
  uint32_t request;   /* 1: someone pressed, and their walk has not begun */
  uint32_t presses;   /* presses accepted since the start */
  uint32_t changed;   /* 1: the state changed and main has not logged it */
};

/* Start in red, at tick 0, with nobody waiting; changed is 1, so main logs
 * the first state. */
void crossing_start(volatile struct crossing *c);

/* One 10 ms tick. Returns 1 if the state changed (then the lamps must
 * change too), 0 if not. */
uint32_t crossing_tick(volatile struct crossing *c);

/* An accepted press (from the button or the terminal), in any state. */
void crossing_press(volatile struct crossing *c);

#endif
