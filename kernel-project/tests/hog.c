/*
 * hog.c (make test-tasks, the program build/hog): task 1 never gives the
 * CPU back and never exits. Task 2 (user2.c) still finishes, but only if the
 * timer takes the CPU away from task 1.
 */
#include "../ulib.h"

TASK_MAIN {
  for (;;) {
    spin(1000);
  }
}
