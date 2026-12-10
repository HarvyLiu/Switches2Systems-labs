/*
 * ulib.h: everything a task may use (given). A task runs in U-mode, and PMP
 * lets it touch only its own two slots (kernel.h): it cannot call the
 * kernel's functions, print by itself or stop the machine. So everything
 * here is static inline, compiled into the task's own code, and the only
 * way out is ecall: a system call.
 *
 * The system calls are the course's own numbers (the ecall chapter, plus
 * write): the number in a7, the arguments in a0 and a1, the answer in a0.
 *   1 putc(c)            print one character
 *   2 puts(s)            print the string at s (up to its 0); -1 if the task
 *                        may not read all of it
 *   3 exit()             this task is done
 *   4 write(buf, len)    print len bytes from buf; answers len, or -1 if the
 *                        buffer is not all in the task's own memory or code
 *   any other number     answers -1
 * (Real kernels have their own tables: xv6's SYS_write is 16, in
 * kernel/syscall.h.)
 *
 * A task is one function, written as
 *     TASK_MAIN { ... sys_exit(); }
 * It must end with sys_exit(): returning would jump to address 0, which is
 * not the task's, and the kernel would kill it.
 */
#ifndef ULIB_H
#define ULIB_H

#include "layout.h"

#define SYS_PUTC  1
#define SYS_PUTS  2
#define SYS_EXIT  3
#define SYS_WRITE 4

/* The task's entry: first in its slot (link.ld), and it never returns. */
#define TASK_MAIN \
  __attribute__((section(".text.entry"), used, noreturn)) static void task_main(void)

/* ecall with the number n and two arguments; the answer comes back in a0. */
static inline int32_t syscall2(uint32_t n, uint32_t arg0, uint32_t arg1) {
  register uint32_t a0 __asm__("a0") = arg0;
  register uint32_t a1 __asm__("a1") = arg1;
  register uint32_t a7 __asm__("a7") = n;
  __asm__ volatile("ecall" : "+r"(a0) : "r"(a1), "r"(a7) : "memory");
  return (int32_t)a0;
}

static inline void sys_putc(char c) { syscall2(SYS_PUTC, (uint8_t)c, 0); }
static inline int32_t sys_puts(const char *s) { return syscall2(SYS_PUTS, (uint32_t)s, 0); }
static inline int32_t sys_write(const void *buf, uint32_t len) { return syscall2(SYS_WRITE, (uint32_t)buf, len); }

__attribute__((noreturn)) static inline void sys_exit(void) {
  syscall2(SYS_EXIT, 0, 0);
  for (;;) {
    /* the kernel never comes back here */
  }
}

/* Print a string with one write(). */
static inline void print(const char *s) {
  uint32_t n = 0;
  while (s[n] != '\0') n++;
  sys_write(s, n);
}

/*
 * A line built up in the task's own memory, then printed with one write().
 * The timer may switch tasks between two system calls, but never during one
 * (the kernel runs with interrupts off), so a line printed at once cannot be
 * cut in two by another task's output.
 *   struct line l;
 *   line_start(&l, "task 1: line "); add_dec(&l, 3); add(&l, "\n"); put_line(&l);
 */
struct line {
  uint32_t n;
  char text[80];
};

static inline void add(struct line *l, const char *s) {
  while (*s != '\0' && l->n < sizeof l->text) l->text[l->n++] = *s++;
}

static inline void line_start(struct line *l, const char *s) {
  l->n = 0;
  add(l, s);
}

/* n in decimal, with a - if it is negative. */
static inline void add_dec(struct line *l, int32_t n) {
  char digits[12];
  int k = sizeof digits;
  uint32_t u = n < 0 ? 0u - (uint32_t)n : (uint32_t)n;
  do {
    digits[--k] = (char)('0' + u % 10);
    u /= 10;
  } while (u != 0);
  if (n < 0) digits[--k] = '-';
  while (k < (int)sizeof digits && l->n < sizeof l->text) l->text[l->n++] = digits[k++];
}

/* n as 0x and 8 hex digits. */
static inline void add_hex(struct line *l, uint32_t n) {
  add(l, "0x");
  for (int shift = 28; shift >= 0; shift -= 4) {
    if (l->n < sizeof l->text) l->text[l->n++] = "0123456789abcdef"[(n >> shift) & 0xf];
  }
}

/* Print the line with one write(); answers what write() answered. */
static inline int32_t put_line(struct line *l) {
  int32_t r = sys_write(l->text, l->n);
  l->n = 0;
  return r;
}

/* Waste about 6 * n steps, so the timer can interrupt the task. */
static inline void spin(int n) {
  for (volatile int i = 0; i < n; i++) {
    /* nothing */
  }
}

#endif
