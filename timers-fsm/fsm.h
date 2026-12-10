/*
 * fsm.h: the crossing light from Part 4 as a state table (fsm.c).
 * Pure logic: no registers, so tests/test_fsm.c can test it on your own
 * computer.
 *
 * The board shows the light on LEDs 0-4 (the crossing layout on the page):
 * three lamps for the cars and two for the people crossing.
 */
#ifndef FSM_H
#define FSM_H

#include <stdint.h>

#define CAR_RED    (1u << 0)   /* LED0 */
#define CAR_AMBER  (1u << 1)   /* LED1 */
#define CAR_GREEN  (1u << 2)   /* LED2 */
#define WALK_RED   (1u << 3)   /* LED3: people wait */
#define WALK_GREEN (1u << 4)   /* LED4: people cross */
#define LAMPS      0x1Fu       /* LEDs 0-4 */

/* The states, numbered as in Part 4: red 00, red and amber 01, green 10,
 * amber 11. NUM_STATES is how many there are. */
enum { RED, RED_AMBER, GREEN, AMBER, NUM_STATES };

/* One row of the table: what to show, for how long, and where to go next.
 * next[0] is the next state when the button is not pressed, next[1] when it
 * is. */
struct state {
  uint32_t lamps;     /* the LEDs to light (CAR_... and WALK_... bits) */
  uint32_t time_ms;   /* how long to show them, in milliseconds */
  uint8_t next[2];    /* the next state: [0] button up, [1] button pressed */
};

/* The table, one row per state, in enum order. */
extern const struct state fsm[NUM_STATES];

/* The state after state s, when pressed is 0 (button up) or 1 (pressed). */
uint32_t next_state(uint32_t s, uint32_t pressed);

#endif
