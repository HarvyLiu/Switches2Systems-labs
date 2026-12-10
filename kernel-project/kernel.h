/*
 * kernel.h: the course's tiny kernel, shared by kernel.c, console.c and
 * (for the layout) the tasks' ulib.h. Given code: read it, do not change it.
 *
 * The memory map is the course machine's (Part 16): RAM from 0 to 0x7ffff,
 * the image's text at 0x00010000 (read-only), its data at 0x00020000, the
 * devices at 0xffff0000. The layout inside it is this lab's own choice
 * (course), and link.ld makes it:
 *
 *   0x00010000  the kernel's code (start.s first)
 *   0x00012000  task 1's code    4 KiB each: a NAPOT region for PMP
 *   0x00013000  task 2's code
 *   0x00014000  task 3's code
 *   0x00020000  the kernel's data: constants, variables, a kernel stack
 *               per task and the boot stack
 *   0x00030000  task 1's memory  4 KiB each: its data, then its stack,
 *   0x00031000  task 2's memory  which starts at the top
 *   0x00032000  task 3's memory
 *
 * Spec facts are from the RISC-V privileged spec v20260120 (machine.html,
 * the HTML's section numbers).
 */
#ifndef KERNEL_H
#define KERNEL_H

#include "layout.h"

/* The devices (the course machine's map). */
#define CONSOLE_OUT ((volatile unsigned char *)0xffff0000u) /* store a byte: it is printed */
#define EXIT        ((volatile uint32_t *)0xffff000cu)      /* store a word: the machine stops */
#define MTIME_LO    ((volatile uint32_t *)0xffff0010u)      /* the timer: 64 bits as two words, */
#define MTIME_HI    ((volatile uint32_t *)0xffff0014u)      /*   low word first; it counts steps */
#define MTIMECMP_LO ((volatile uint32_t *)0xffff0018u)
#define MTIMECMP_HI ((volatile uint32_t *)0xffff001cu)

/* CSR access. csr_read(mcause) reads it; the others write, set or clear bits. */
#define csr_read(csr) ({ uint32_t v_; __asm__ volatile("csrr %0, " #csr : "=r"(v_)); v_; })
#define csr_write(csr, v) __asm__ volatile("csrw " #csr ", %0" : : "r"((uint32_t)(v)))
#define csr_set(csr, v) __asm__ volatile("csrs " #csr ", %0" : : "r"((uint32_t)(v)))
#define csr_clear(csr, v) __asm__ volatile("csrc " #csr ", %0" : : "r"((uint32_t)(v)))

/* mstatus (2.1.1.6) and mie (2.1.1.9). */
#define MSTATUS_MIE  (1u << 3)
#define MSTATUS_MPP  (3u << 11)  /* the mode mret returns to: 0 U, 3 M */
#define MIE_MTIE     (1u << 7)   /* the timer may interrupt */

/* mcause (2.1.1.15). */
#define CAUSE_ECALL_U     8u
#define CAUSE_TIMER       0x80000007u   /* the interrupt bit, and code 7 */

/* The system call numbers (course; ulib.h has the same). */
#define SYS_PUTC  1
#define SYS_PUTS  2
#define SYS_EXIT  3
#define SYS_WRITE 4

/* A PMP config byte (2.1.7): R, W, X, the mode A (bits 4:3), L. */
#define PMP_R      0x01u
#define PMP_W      0x02u
#define PMP_X      0x04u
#define PMP_NAPOT  0x18u   /* A = 3: a naturally aligned power-of-two region */

/*
 * The saved registers of a task: 32 words, which trap.s stores at the top
 * of the task's kernel stack. Slot 0 holds mepc, the PC to go back to;
 * slot i holds register xi (x0 is always 0, so its slot holds the PC).
 */
#define FRAME_WORDS 32
#define REG_PC  0
#define REG_SP  2
#define REG_A0  10
#define REG_A1  11
#define REG_A7  17

#define KSTACK_WORDS 256  /* course: 1 KiB of kernel stack per task */
#define SLICE 1000        /* course: the steps in one time slice (mtime counts steps) */

enum state { EMPTY, READY, DONE };

/* What the kernel keeps for each task: its process control block. */
struct task {
  int id;                  /* 1, 2 or 3: the slot it was linked into */
  enum state state;
  uint32_t *frame;         /* its saved registers, at the top of its kernel stack */
  uint32_t *kstack_top;    /* one past the end of its kernel stack: mscratch while it runs */
  uint32_t code, mem;      /* where its code and its memory start (SLOT_SIZE bytes each) */
  uint32_t pmpaddr0;       /* PMP entry 0: its code, R and X */
  uint32_t pmpaddr1;       /* PMP entry 1: its memory, R and W */
};

/* trap.s */
void user_vec(void);                            /* every trap from a task comes here */
void kernel_vec(void);                          /* every trap while the kernel runs: a panic */
__attribute__((noreturn)) void trap_return(uint32_t *frame); /* run the task whose frame this is */

/* kernel.c */
uint32_t *trap(uint32_t *frame);                /* trap.s calls it; it returns the frame to run */
__attribute__((noreturn)) void kmain(void);     /* start.s calls it */

/* console.c: the kernel's own output, straight to the console device */
void kputc(char c);
void kputs(const char *s);
void kputhex(uint32_t n);
void kputdec(uint32_t n);
__attribute__((noreturn)) void halt(uint32_t code);  /* store code to EXIT */
__attribute__((noreturn)) void kpanic(void);         /* kernel_vec calls it */

#endif
