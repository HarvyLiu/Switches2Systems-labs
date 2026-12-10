/*
 * hello.c (make test-syscall): the system calls, and the kernel's checks of
 * the buffers a task names. Each line says what the kernel answered.
 */
#include "../ulib.h"

static char mine[8] = "mine!\n";

static void answer(const char *what, int32_t got) {
  struct line l;
  line_start(&l, what);
  add(&l, " answers ");
  add_dec(&l, got);
  add(&l, "\n");
  put_line(&l);
}

TASK_MAIN {
  answer("write(\"hello from task 1\\n\", 18)", sys_write("hello from task 1\n", 18));
  answer("write(mine, 6)", sys_write(mine, 6));
  answer("write(mine, 0)", sys_write(mine, 0));
  sys_putc('p');
  sys_putc('\n');
  sys_puts("puts prints up to the 0\n");
  answer("write(the kernel's memory, 16)", sys_write((const void *)KERNEL_DATA, 16));
  answer("write(the kernel's memory, 0)", sys_write((const void *)KERNEL_DATA, 0));
  answer("write(task 2's memory, 4)", sys_write((const void *)TASK_MEM(2), 4));
  answer("write(the last 2 bytes of my memory, 4)", sys_write((const void *)(TASK_MEM(1) + SLOT_SIZE - 2), 4));
  answer("write(the last 2 bytes of my memory, 3)", sys_write((const void *)(TASK_MEM(1) + SLOT_SIZE - 2), 3));
  answer("write(mine, 0xfffffff0)", sys_write(mine, 0xfffffff0u));
  answer("write(the console, 1)", sys_write((const void *)0xffff0000u, 1));
  answer("puts(the kernel's memory)", sys_puts((const char *)KERNEL_DATA));
  answer("system call 99", syscall2(99, 0, 0));
  sys_exit();
}
