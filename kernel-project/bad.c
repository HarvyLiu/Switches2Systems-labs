/*
 * bad.c: task 3 of the program build/tasks, which misbehaves. First it asks
 * the kernel to print the kernel's own memory, which a careful kernel
 * refuses. Then it stores to the kernel's memory itself: PMP stops the store
 * (a store access fault, mcause 7), and the kernel kills the task.
 */
#include "ulib.h"

TASK_MAIN {
  struct line l;
  line_start(&l, "task 3: write() of the kernel's memory answers ");
  add_dec(&l, sys_write((const void *)KERNEL_DATA, 16));
  add(&l, "\n");
  put_line(&l);
  print("task 3: now a store to the kernel's memory\n");
  *(volatile uint32_t *)KERNEL_DATA = 0;
  print("task 3: the store worked, so PMP is not protecting the kernel\n");
  sys_exit();
}
