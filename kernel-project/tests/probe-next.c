/*
 * probe-next.c (make test-user): may task 1 read the memory slot right after
 * its own (task 2's)? Only if its NAPOT region is too big: it must be 4 KiB
 * exactly. A load access fault (mcause 5) is right.
 */
#include "../ulib.h"

TASK_MAIN {
  uint32_t v = *(volatile uint32_t *)TASK_MEM(2);
  *(volatile uint32_t *)TASK_MEM(1) = v;
  sys_exit();
}
