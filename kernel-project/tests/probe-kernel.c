/*
 * probe-kernel.c (make test-user): may the task store to the kernel's
 * memory? No PMP entry matches, and in U-mode that means no (mcause 7).
 */
#include "../ulib.h"

TASK_MAIN {
  *(volatile uint32_t *)(KERNEL_DATA + 0x40) = 0;
  sys_exit();
}
