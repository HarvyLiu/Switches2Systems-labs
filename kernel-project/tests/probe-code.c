/*
 * probe-code.c (make test-user): may the task overwrite its own code? PMP
 * entry 0 gives it R and X there, not W: a store access fault (mcause 7,
 * mtval = the address), and the kernel kills the task.
 */
#include "../ulib.h"

TASK_MAIN {
  *(volatile uint32_t *)(TASK_CODE(1) + 0x100) = 0;
  sys_exit();
}
