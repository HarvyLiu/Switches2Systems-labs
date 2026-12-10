/*
 * probe-console.c (make test-user): may the task print by storing to the
 * console device itself? No PMP entry covers the devices: a store access
 * fault (mcause 7), and nothing is printed.
 */
#include "../ulib.h"

TASK_MAIN {
  *(volatile unsigned char *)0xffff0000u = '!';
  sys_exit();
}
