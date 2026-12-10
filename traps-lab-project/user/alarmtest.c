// Course test program: alarmtest checks sigalarm() and sigreturn()
// (checkpoint 3); make test runs it. Every test prints one line:
//   alarmtest: NAME ok
//   alarmtest: NAME: what went wrong
// The handlers print nothing, so the output is the same on every run.

#include "kernel/types.h"
#include "kernel/syscall.h"
#include "user/user.h"

#if !defined(SYS_sigalarm) || !defined(SYS_sigreturn)

int
main(void)
{
  printf("alarmtest: no SYS_sigalarm or SYS_sigreturn in kernel/syscall.h yet\n");
  exit(1);
}

#else

volatile int alarm_calls;  // handler calls so far
volatile int alarm_depth;  // handlers running right now
volatile int alarm_most;   // the most handlers that ever ran at once

// The first function in the file, so the linker puts it at address 0
// (see user/alarmtest.sym). A handler at address 0 is still a handler.
void
handler_at_zero(void)
{
  alarm_calls++;
  sigreturn();
}

void
counting_handler(void)
{
  alarm_calls++;
  sigreturn();
}

// Spin in user mode until *p >= want, for at most maxticks timer ticks.
// Asks the kernel for the time only every 2^20 rounds, so nearly all the
// time is spent in user mode, where the timer interrupts count.
static int
spin_until(volatile int *p, int want, int maxticks)
{
  int t0 = uptime();
  for (uint64 i = 0;; i++) {
    if (*p >= want)
      return 1;
    if ((i & 0xfffff) == 0 && uptime() - t0 > maxticks)
      return 0;
  }
}

static int
test_handler(void)
{
  alarm_calls = 0;
  sigalarm(2, handler_at_zero);
  int ok = spin_until(&alarm_calls, 1, 30);
  sigalarm(0, 0);
  if (!ok) {
    printf("alarmtest: handler: never called in 30 ticks (the handler is at "
           "address %p)\n",
           (void *)handler_at_zero);
    return 0;
  }
  printf("alarmtest: handler ok\n");
  return 1;
}

// The registers test. The interrupted code below sets 26 registers,
// spins until the handler has run, then stores them in regs_after.
// The handler stops the alarm and overwrites the same registers before
// it calls sigreturn(), so only the kernel can put them back. ra holds
// a bad address, so a handler that returns with ret instead of
// sigreturn() crashes instead of passing by luck.
#define NREGS 26
uint64 regs_after[NREGS];
uint64 sp_before, sp_after;
int starts; // times the interrupted code started: must be 1
static char *regnames[NREGS] = {
  "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7", "t0",
  "t1", "t2", "t3", "t4", "t5", "s1", "s2", "s3", "s4",
  "s5", "s6", "s7", "s8", "s9", "s10", "s11", "ra",
};
static uint64 regs_want[NREGS] = {
  0x5eed0000000000a0, 0x5eed0000000000a1, 0x5eed0000000000a2,
  0x5eed0000000000a3, 0x5eed0000000000a4, 0x5eed0000000000a5,
  0x5eed0000000000a6, 0x5eed0000000000a7, 0x5eed0000000000f0,
  0x5eed0000000000f1, 0x5eed0000000000f2, 0x5eed0000000000f3,
  0x5eed0000000000f4, 0,                  0x5eed0000000000b1,
  0x5eed0000000000b2, 0x5eed0000000000b3, 0x5eed0000000000b4,
  0x5eed0000000000b5, 0x5eed0000000000b6, 0x5eed0000000000b7,
  0x5eed0000000000b8, 0x5eed0000000000b9, 0x5eed0000000000ba,
  0x5eed0000000000bb, 0x5eed0000000000c1,
};

void
trashing_handler(void)
{
  alarm_calls++;
  sigalarm(0, 0);
  asm volatile("li a0, -1\n li a1, -1\n li a2, -1\n li a3, -1\n"
               "li a4, -1\n li a5, -1\n li a6, -1\n li a7, -1\n"
               "li t0, -1\n li t1, -1\n li t2, -1\n li t3, -1\n"
               "li t4, -1\n li t5, -1\n"
               "li s1, -1\n li s2, -1\n li s3, -1\n li s4, -1\n"
               "li s5, -1\n li s6, -1\n li s7, -1\n li s8, -1\n"
               "li s9, -1\n li s10, -1\n li s11, -1\n"
               :
               :
               : "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7", "t0",
                 "t1", "t2", "t3", "t4", "t5", "s1", "s2", "s3", "s4", "s5",
                 "s6", "s7", "s8", "s9", "s10", "s11");
  sigreturn();
}

static int
test_registers(void)
{
  alarm_calls = 0;
  starts = 0;
  sigalarm(1, trashing_handler);
  asm volatile(
      "la t6, starts\n lw t5, 0(t6)\n addi t5, t5, 1\n sw t5, 0(t6)\n"
      "la t6, sp_before\n sd sp, 0(t6)\n"
      "li a0, 0x5eed0000000000a0\n li a1, 0x5eed0000000000a1\n"
      "li a2, 0x5eed0000000000a2\n li a3, 0x5eed0000000000a3\n"
      "li a4, 0x5eed0000000000a4\n li a5, 0x5eed0000000000a5\n"
      "li a6, 0x5eed0000000000a6\n li a7, 0x5eed0000000000a7\n"
      "li t0, 0x5eed0000000000f0\n li t1, 0x5eed0000000000f1\n"
      "li t2, 0x5eed0000000000f2\n li t3, 0x5eed0000000000f3\n"
      "li t4, 0x5eed0000000000f4\n"
      "li s1, 0x5eed0000000000b1\n li s2, 0x5eed0000000000b2\n"
      "li s3, 0x5eed0000000000b3\n li s4, 0x5eed0000000000b4\n"
      "li s5, 0x5eed0000000000b5\n li s6, 0x5eed0000000000b6\n"
      "li s7, 0x5eed0000000000b7\n li s8, 0x5eed0000000000b8\n"
      "li s9, 0x5eed0000000000b9\n li s10, 0x5eed0000000000ba\n"
      "li s11, 0x5eed0000000000bb\n li ra, 0x5eed0000000000c1\n"
      // t5 counts down, so the loop ends even if the handler never runs.
      "li t5, 0x40000000\n"
      "1: addi t5, t5, -1\n beqz t5, 2f\n"
      "la t6, alarm_calls\n lw t6, 0(t6)\n beqz t6, 1b\n"
      "2: la t6, regs_after\n"
      "sd a0, 0(t6)\n sd a1, 8(t6)\n sd a2, 16(t6)\n sd a3, 24(t6)\n"
      "sd a4, 32(t6)\n sd a5, 40(t6)\n sd a6, 48(t6)\n sd a7, 56(t6)\n"
      "sd t0, 64(t6)\n sd t1, 72(t6)\n sd t2, 80(t6)\n sd t3, 88(t6)\n"
      "sd t4, 96(t6)\n sd t5, 104(t6)\n"
      "sd s1, 112(t6)\n sd s2, 120(t6)\n sd s3, 128(t6)\n sd s4, 136(t6)\n"
      "sd s5, 144(t6)\n sd s6, 152(t6)\n sd s7, 160(t6)\n sd s8, 168(t6)\n"
      "sd s9, 176(t6)\n sd s10, 184(t6)\n sd s11, 192(t6)\n sd ra, 200(t6)\n"
      "la t6, sp_after\n sd sp, 0(t6)\n"
      :
      :
      : "ra", "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7", "t0", "t1",
        "t2", "t3", "t4", "t5", "t6", "s1", "s2", "s3", "s4", "s5", "s6",
        "s7", "s8", "s9", "s10", "s11", "memory");
  sigalarm(0, 0);
  if (alarm_calls == 0) {
    printf("alarmtest: registers: the handler never ran\n");
    return 0;
  }
  if (alarm_calls > 1) {
    printf("alarmtest: registers: the handler ran %d times after sigalarm(0, 0)\n",
           alarm_calls);
    return 0;
  }
  if (starts != 1) {
    printf("alarmtest: registers: the interrupted code started %d times, want 1 "
           "(it must go on where the alarm stopped it)\n",
           starts);
    return 0;
  }
  // a0 is checked first: sigreturn() is a system call, and the kernel
  // puts every system call's return value in a0.
  for (int i = 0; i < NREGS; i++) {
    if (i == 13)
      continue; // t5 is the loop counter
    if (regs_after[i] != regs_want[i]) {
      printf("alarmtest: registers: %s is %p after the handler, want %p\n",
             regnames[i], (void *)regs_after[i], (void *)regs_want[i]);
      return 0;
    }
  }
  if (sp_after != sp_before) {
    printf("alarmtest: registers: sp is %p after the handler, want %p\n",
           (void *)sp_after, (void *)sp_before);
    return 0;
  }
  printf("alarmtest: registers ok\n");
  return 1;
}

static int
test_again(void)
{
  alarm_calls = 0;
  sigalarm(2, counting_handler);
  int ok = spin_until(&alarm_calls, 5, 100);
  sigalarm(0, 0);
  if (!ok) {
    printf("alarmtest: again: %d calls in 100 ticks with sigalarm(2, ...), want "
           "at least 5\n",
           alarm_calls);
    return 0;
  }
  printf("alarmtest: again ok\n");
  return 1;
}

// sigalarm(2, ...) for 50 ticks: about 25 calls. A kernel that forgets
// to start counting again after a call gives one call per tick (about
// 50); one that waits a tick too long gives one call every 3 ticks
// (about 17).
static int
test_interval(void)
{
  volatile int never = 0;
  alarm_calls = 0;
  sigalarm(2, counting_handler);
  spin_until(&never, 1, 50);
  sigalarm(0, 0);
  if (alarm_calls < 21 || alarm_calls > 29) {
    printf("alarmtest: interval: %d calls in 50 ticks with sigalarm(2, ...), "
           "want about 25\n",
           alarm_calls);
    return 0;
  }
  printf("alarmtest: interval ok\n");
  return 1;
}

void
slow_handler(void)
{
  alarm_depth++;
  if (alarm_depth > alarm_most)
    alarm_most = alarm_depth;
  alarm_calls++;
  // Run for about 5 ticks: several timer interrupts arrive while the
  // handler runs in user mode.
  int t0 = uptime();
  for (uint64 i = 0;; i++)
    if ((i & 0xfffff) == 0 && uptime() - t0 >= 5)
      break;
  alarm_depth--;
  sigreturn();
}

static int
test_not_reentered(void)
{
  alarm_calls = 0;
  alarm_depth = 0;
  alarm_most = 0;
  sigalarm(1, slow_handler);
  int ok = spin_until(&alarm_calls, 2, 100);
  sigalarm(0, 0);
  if (alarm_most > 1) {
    printf("alarmtest: not reentered: the handler was called again while it ran "
           "(%d at once)\n",
           alarm_most);
    return 0;
  }
  if (!ok) {
    printf("alarmtest: not reentered: %d calls in 100 ticks, want 2 (one after "
           "the other)\n",
           alarm_calls);
    return 0;
  }
  printf("alarmtest: not reentered ok\n");
  return 1;
}

static int
test_off(void)
{
  volatile int never = 0;
  alarm_calls = 0;
  sigalarm(1, counting_handler);
  spin_until(&alarm_calls, 1, 30);
  sigalarm(0, 0);
  int before = alarm_calls;
  spin_until(&never, 1, 10); // just spin for 10 ticks
  if (alarm_calls != before) {
    printf("alarmtest: off: %d more calls after sigalarm(0, 0)\n",
           alarm_calls - before);
    return 0;
  }
  printf("alarmtest: off ok\n");
  return 1;
}

// A child turns its alarm on and exits with it still on. The next child
// gets the same slot in the kernel's process table, so a kernel that
// does not clear the alarm for a new process hands it the old one (and
// its handler runs in a process that never called sigalarm()).
static int
test_fresh(void)
{
  int pid = fork();
  if (pid < 0) {
    printf("alarmtest: fresh: fork failed\n");
    return 0;
  }
  if (pid == 0) {
    sigalarm(1, counting_handler);
    exit(0);
  }
  wait(0);
  pid = fork();
  if (pid < 0) {
    printf("alarmtest: fresh: fork failed\n");
    return 0;
  }
  if (pid == 0) {
    volatile int never = 0;
    alarm_calls = 0;
    spin_until(&never, 1, 10); // spin in user mode for 10 ticks
    exit(alarm_calls == 0 ? 0 : 1);
  }
  int status = -1;
  wait(&status);
  if (status != 0) {
    printf("alarmtest: fresh: a new process got the alarm of the process that "
           "exited before it\n");
    return 0;
  }
  printf("alarmtest: fresh ok\n");
  return 1;
}

int
main(void)
{
  if (!test_handler()) {
    printf("alarmtest: the other tests need the handler to run\n");
    exit(1);
  }
  int ok = test_registers();
  ok &= test_again();
  ok &= test_interval();
  ok &= test_not_reentered();
  ok &= test_off();
  ok &= test_fresh();
  printf("alarmtest: %s\n", ok ? "all ok" : "some tests failed");
  exit(ok ? 0 : 1);
}

#endif
