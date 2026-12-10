#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// ---------------------------------------------------------------------
// Lab sleep-wakeup (course code): counting semaphores in the kernel.
//
// semcreate(value) makes a semaphore and returns its id (or -1).
// semdown(id) waits until the value is above 0, then takes one.
// semup(id) adds one, and wakes the processes waiting in semdown.
//
// There is a fixed table of NSEM semaphores, never freed (reboot xv6 to
// get them back). Each has its own spinlock, the condition lock that
// protects its value. Its wait channel is its own address: s.

#define NSEM 64

struct ksem {
  struct spinlock lock; // the condition lock: protects value
  int value;            // how many semdown()s may pass without waiting
  int used;             // handed out by semcreate (under semtable_lock)
};

static struct ksem sems[NSEM];
static struct spinlock semtable_lock = {0, "semtable", 0};

uint64
sys_semcreate(void)
{
  int value;

  argint(0, &value);
  if (value < 0)
    return -1;
  acquire(&semtable_lock);
  for (int i = 0; i < NSEM; i++) {
    if (!sems[i].used) {
      sems[i].used = 1;
      initlock(&sems[i].lock, "sem");
      sems[i].value = value;
      release(&semtable_lock);
      return i;
    }
  }
  release(&semtable_lock);
  return -1;
}

// The semaphore with this id, or 0 if there is none.
static struct ksem *
getsem(int id)
{
  struct ksem *s = 0;

  acquire(&semtable_lock);
  if (id >= 0 && id < NSEM && sems[id].used)
    s = &sems[id];
  release(&semtable_lock);
  return s;
}

// semdown(id): wait while the value is 0, then take one (value - 1) and
// return 0. Waiting means sleeping on the channel s, never spinning.
// Return -1 if there is no such semaphore, or if the process is killed
// while it waits (without taking one).
uint64
sys_semdown(void)
{
  int id;
  struct ksem *s;

  argint(0, &id);
  if ((s = getsem(id)) == 0)
    return -1;

  // Your code here.

  return -1;
}

// semup(id): add one to the value and wake the processes sleeping on s.
// Return 0, or -1 if there is no such semaphore.
uint64
sys_semup(void)
{
  int id;
  struct ksem *s;

  argint(0, &id);
  if ((s = getsem(id)) == 0)
    return -1;

  // Your code here.

  return -1;
}

// procstate(pid): the state of the process with this pid (enum procstate
// in kernel/proc.h: 2 is SLEEPING, 5 is ZOMBIE), or -1 if there is none.
// semtest uses it to tell a sleeping process from a spinning one.
uint64
sys_procstate(void)
{
  int pid;

  argint(0, &pid);
  return kprocstate(pid);
}
