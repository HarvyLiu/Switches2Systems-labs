/* states.c: the process state machine. Write next_state.
 *
 * There are five legal moves, one for each arrow of the state diagram:
 *   READY   + SCHEDULED -> RUNNING
 *   RUNNING + TIMER     -> READY
 *   RUNNING + START_IO  -> BLOCKED
 *   BLOCKED + IO_DONE   -> READY
 *   RUNNING + EXIT      -> DONE
 * Every other pair of a state and an event is ILLEGAL.
 * A switch on state, with a switch or ifs on event inside, works well.
 */
#include "states.h"

int next_state(int state, int event) {
  (void)state;
  (void)event;
  return ILLEGAL; /* replace this */
}
