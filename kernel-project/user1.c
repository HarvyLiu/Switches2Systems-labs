/*
 * user1.c: task 1 of the program build/tasks. It prints five lines, wasting
 * time between them so the timer interrupts it, says where its counter
 * lives, and exits.
 */
#include "ulib.h"

static int counter; /* in task 1's memory slot, from 0x00030000 */

TASK_MAIN {
  struct line l;
  for (counter = 1; counter <= 5; counter++) {
    line_start(&l, "task 1: line ");
    add_dec(&l, counter);
    add(&l, "\n");
    put_line(&l);
    spin(400);
  }
  line_start(&l, "task 1: my counter is at ");
  add_hex(&l, (uint32_t)&counter);
  add(&l, "\n");
  put_line(&l);
  sys_exit();
}
