/*
 * user2.c: task 2 of the programs build/tasks and build/hog. The same as
 * task 1, but it counts down, and its counter lives in task 2's memory.
 */
#include "ulib.h"

static int counter = 5; /* in task 2's memory slot, from 0x00031000 */

TASK_MAIN {
  struct line l;
  for (; counter >= 1; counter--) {
    line_start(&l, "task 2: line ");
    add_dec(&l, counter);
    add(&l, "\n");
    put_line(&l);
    spin(400);
  }
  line_start(&l, "task 2: my counter is at ");
  add_hex(&l, (uint32_t)&counter);
  add(&l, "\n");
  put_line(&l);
  sys_exit();
}
