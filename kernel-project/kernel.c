/*
 * kernel.c: the course's tiny kernel. It runs up to three tasks in U-mode,
 * each shut in its own two slots by PMP, takes their system calls on a
 * kernel stack, and switches between them round robin on the timer.
 *
 * Spec facts are from the RISC-V privileged spec v20260120 (machine.html,
 * the HTML's section numbers); the layout, the system call numbers, SLICE
 * and the messages are this course's own choices.
 *
 * The three checkpoints, in order (make test-user, test-syscall, test-tasks):
 *   TODO (user)     napot(), task_init(), run() and the PMP and MPP lines of
 *                   kmain(): the first task runs in U-mode, shut in by PMP
 *   TODO (syscall)  user_range_ok() and the system calls in trap()
 *   TODO (tasks)    set_timer(), next_task(), the timer case in trap() and
 *                   the timer lines of kmain(): round robin
 */
#include "kernel.h"

/* The linker script says where each slot's code ends (link.ld). */
extern char __task1_end[], __task2_end[], __task3_end[];

static struct task tasks[MAX_TASKS];
static uint32_t kstacks[MAX_TASKS][KSTACK_WORDS] __attribute__((aligned(16)));
static struct task *current; /* the task that is running, or that trapped */

/* ------------------------------------------------------------ TODO (user) */

/*
 * The pmpaddr value for a NAPOT region of size bytes at base (2.1.7.1).
 * size is a power of two, at least 8, and base a multiple of it: the
 * register holds base >> 2 with the low log2(size) - 3 bits all ones.
 * For 4 KiB at 0x00012000 that is 0x000049ff.
 */
static uint32_t napot(uint32_t base, uint32_t size) {
  /* TODO (user): one line. */
  (void)base;
  (void)size;
  return 0;
}

/*
 * Set up the task in slot id before it first runs, the way OSTEP's
 * Figure 6.2 does it: a saved frame on its kernel stack that looks as though
 * the task had trapped just before its first instruction. Every register 0,
 * but the PC (its first instruction, the start of its code slot) and sp (the
 * top of its memory slot: its stack grows down from there).
 */
static void task_init(struct task *t, int id) {
  t->id = id;
  t->code = TASK_CODE(id);
  t->mem = TASK_MEM(id);
  t->kstack_top = &kstacks[id - 1][KSTACK_WORDS];
  t->frame = t->kstack_top - FRAME_WORDS;
  for (int i = 0; i < FRAME_WORDS; i++) t->frame[i] = 0;
  t->frame[REG_PC] = 0;      /* TODO (user): its first instruction */
  t->frame[REG_SP] = 0;      /* TODO (user): the top of its memory slot */
  t->pmpaddr0 = napot(0, 0); /* TODO (user): its code slot, SLOT_SIZE bytes */
  t->pmpaddr1 = napot(0, 0); /* TODO (user): its memory slot, SLOT_SIZE bytes */
  t->state = READY;
}

/*
 * Make t the running task, and answer its frame for trap_return. Its PMP
 * regions replace the last task's (the configs in pmpcfg0 never change), and
 * mscratch gets the top of its kernel stack, for its next trap (trap.s).
 */
static uint32_t *run(struct task *t) {
  /* TODO (user): write pmpaddr0, pmpaddr1 and mscratch (csr_write). */
  current = t;
  return t->frame;
}

/* --------------------------------------------------------- TODO (syscall) */

/*
 * May the task t name the len bytes at addr? Only if they are all in its own
 * code slot or all in its own memory slot: the regions PMP lets it read. A
 * user pointer cannot be trusted; the kernel itself may read anything, so it
 * must check before it reads for the task. len 0 names no byte at all, so
 * any addr is fine. Careful: addr + len may wrap around past 0xffffffff.
 */
static int user_range_ok(const struct task *t, uint32_t addr, uint32_t len) {
  /* TODO (syscall) */
  (void)t;
  (void)addr;
  (void)len;
  return 0;
}

/* ----------------------------------------------------------- TODO (tasks) */

/*
 * The next time slice: the timer interrupts once mtime >= mtimecmp
 * (2.1.2.1), so mtimecmp = mtime + SLICE. mtimecmp is two words; on RV32 the
 * spec's order keeps it from ever being less than both the old and the new
 * value: the low word to all ones, then the high word, then the low word.
 * (mtime's low word may carry into its high word.)
 */
static void set_timer(void) {
  /* TODO (tasks) */
}

/* No task is READY: they have all exited or been killed. */
__attribute__((noreturn)) static void all_done(void) {
  kputs("kernel: all tasks are done\n");
  halt(0);
}

/*
 * Round robin: the first READY task after t, in slot order, wrapping
 * around; t itself if it is the only one left. If none is READY, the run is
 * over: all_done().
 */
static struct task *next_task(struct task *t) {
  /* TODO (tasks): look at the other tasks too. For now, only t. */
  if (t->state == READY) return t;
  all_done();
}

/* ------------------------------------------------------------------ given */

/* The task did something it may not do: say why, and never run it again. */
static void kill(struct task *t, uint32_t mcause, uint32_t mtval) {
  kputs("task ");
  kputdec((uint32_t)t->id);
  kputs(" killed: mcause ");
  kputhex(mcause);
  kputs(", mtval ");
  kputhex(mtval);
  kputc('\n');
  t->state = DONE;
}

/* System call 2: print the string at s, up to its 0, if the task may read all of it. */
static void sys_puts(struct task *t, uint32_t *frame) {
  uint32_t s = frame[REG_A0];
  uint32_t n = 0;
  for (;;) {
    if (!user_range_ok(t, s + n, 1)) {
      frame[REG_A0] = (uint32_t)-1;
      return;
    }
    if (*(const char *)(s + n) == '\0') break;
    n++;
  }
  for (uint32_t i = 0; i < n; i++) kputc(((const char *)s)[i]);
}

/*
 * Every trap from a task comes here, on that task's kernel stack, with its
 * registers saved in frame (trap.s). The answer is the frame of the task to
 * run next: the same one, or another.
 */
uint32_t *trap(uint32_t *frame) {
  struct task *t = current;
  uint32_t mcause = csr_read(mcause);

  if (mcause == CAUSE_TIMER) {
    /* The time slice is over: the timer for the next one. */
    set_timer();
    /* TODO (tasks): answer the frame of the next READY task instead
       (next_task). */
    return run(t);
  }

  if (mcause == CAUSE_ECALL_U) {
    /* TODO (syscall): mepc (frame[REG_PC]) is the ecall itself. Go back
       past it, or the task makes the same call again and again. */
    switch (frame[REG_A7]) {
    case SYS_PUTC:
      kputc((char)frame[REG_A0]);
      break;
    case SYS_PUTS:
      sys_puts(t, frame);
      break;
    case SYS_EXIT:
      t->state = DONE;
      break;
    /* TODO (syscall): SYS_WRITE, write(a0 = buffer, a1 = length): if the
       task may name the whole buffer (user_range_ok), print its bytes and
       answer the length in a0; if not, print nothing and answer -1. */
    default:
      frame[REG_A0] = (uint32_t)-1; /* no such system call */
      break;
    }
  } else {
    /* Any other trap: the task tried something PMP or U-mode forbids. */
    kill(t, mcause, csr_read(mtval));
  }

  /* The same task goes on, unless it exited or was killed. */
  return run(t->state == READY ? t : next_task(t));
}

/*
 * The kernel starts here, in M-mode, on the boot stack (start.s). It sets up
 * every slot that has code, then "returns from a trap" into the first task.
 */
void kmain(void) {
  char *ends[MAX_TASKS] = { __task1_end, __task2_end, __task3_end };
  int n = 0;
  for (int id = 1; id <= MAX_TASKS; id++) {
    if ((uint32_t)ends[id - 1] > TASK_CODE(id)) {
      task_init(&tasks[id - 1], id);
      n++;
    }
  }
  kputs("kernel: ");
  kputdec((uint32_t)n);
  kputs(n == 1 ? " task\n" : " tasks\n");
  if (n == 0) all_done();

  /*
   * TODO (user): PMP (2.1.7). Entry 0 is the running task's code (NAPOT, R
   * and X), entry 1 its memory (NAPOT, R and W): write both config bytes to
   * pmpcfg0 (entry 0 in bits 7:0, entry 1 in bits 15:8; kernel.h has the
   * PMP_ bits). Nothing else matches, so in U-mode everything else faults:
   * the kernel, the other tasks, the devices. M-mode is not checked (no
   * entry is locked), so the kernel still sees it all.
   *
   * TODO (user): mret goes to the mode in mstatus.MPP (2.1.1.6.1). Make it
   * U (0).
   */

  /* TODO (tasks): the timer interrupts the tasks: set it for the first
     slice (set_timer), and enable it in mie (MIE_MTIE). In U-mode an
     M-mode interrupt is taken whatever mstatus.MIE says (2.1.1.6.1); the
     kernel keeps MIE = 0, so nothing interrupts the kernel itself. */

  struct task *first = &tasks[0];
  while (first->state != READY) first++;
  trap_return(run(first));
}
