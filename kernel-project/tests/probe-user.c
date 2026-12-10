/*
 * probe-user.c (make test-user): is the task in U-mode, with its own memory?
 * It stores to its memory and loads the value back (PMP entry 1 must allow
 * both), then reads mstatus. In M-mode that works; in U-mode a CSR of
 * M-mode is an illegal instruction (mcause 2, mtval = the instruction), and
 * the kernel kills the task. If the value did not come back, ebreak
 * (mcause 3) instead.
 */
#include "../ulib.h"

static volatile uint32_t box;

TASK_MAIN {
  box = 0x1234abcd;
  if (box == 0x1234abcd) {
    uint32_t v;
    __asm__ volatile("csrr %0, mstatus" : "=r"(v));
    box = v;
  } else {
    __asm__ volatile("ebreak");
  }
  sys_exit();
}
