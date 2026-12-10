/* test_states.c: try every pair of a state and an event. */
#include <stdio.h>
#include "states.h"

static const char *SNAME[] = {"READY", "RUNNING", "BLOCKED", "DONE"};
static const char *ENAME[] = {"SCHEDULED", "TIMER", "START_IO", "IO_DONE", "EXIT"};

static const char *name(int s) { return s == ILLEGAL ? "ILLEGAL" : SNAME[s]; }

int main(void) {
  /* want[state][event] */
  static const int want[4][5] = {
    /* READY   */ {RUNNING, ILLEGAL, ILLEGAL, ILLEGAL, ILLEGAL},
    /* RUNNING */ {ILLEGAL, READY, BLOCKED, ILLEGAL, DONE},
    /* BLOCKED */ {ILLEGAL, ILLEGAL, ILLEGAL, READY, ILLEGAL},
    /* DONE    */ {ILLEGAL, ILLEGAL, ILLEGAL, ILLEGAL, ILLEGAL},
  };
  int passed = 0, total = 0;
  for (int s = READY; s <= DONE; s++) {
    for (int e = SCHEDULED; e <= EXIT; e++) {
      int got = next_state(s, e);
      total++;
      if (got == want[s][e]) {
        passed++;
        if (want[s][e] != ILLEGAL) printf("PASS  %s + %s -> %s\n", SNAME[s], ENAME[e], name(got));
      } else {
        printf("FAIL  %s + %s: got %s, want %s\n", SNAME[s], ENAME[e], name(got), name(want[s][e]));
      }
    }
  }
  printf("%d of %d passed\n", passed, total);
  return passed == total ? 0 : 1;
}
