#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;

// Course tests of the lab's first two checkpoints. main() runs them
// once at boot, on hart 0, right after kinit(): no other hart and no
// process is running yet. Each prints one line: "<name>: ok" or what
// went wrong. Do not change them; make test reads their lines.

// Checkpoint 1: the reference counts of kalloc.c.
static void
kreftest(void)
{
  char *pa = kalloc();
  int n;

  if (pa == 0) {
    printk("kreftest: kalloc() gave no page\n");
    return;
  }
  if ((n = krefcount(pa)) != 1) {
    printk("kreftest: a page from kalloc() has count %d, want 1\n", n);
    return;
  }
  pa[100] = 'x';
  kref(pa);
  if ((n = krefcount(pa)) != 2) {
    printk("kreftest: after kref() the count is %d, want 2\n", n);
    return;
  }
  kfree(pa);
  if ((n = krefcount(pa)) != 1) {
    printk("kreftest: after kref() and one kfree() the count is %d, want 1\n", n);
    return;
  }
  if (pa[100] != 'x') {
    printk("kreftest: kfree() freed a page that still has a reference\n");
    return;
  }
  kfree(pa);
  if ((n = krefcount(pa)) != 0) {
    printk("kreftest: after the last kfree() the count is %d, want 0\n", n);
    return;
  }
  // kalloc() hands out the page kfree() freed last.
  char *again = kalloc();
  if (again != pa) {
    printk("kreftest: the last kfree() did not put the page back on the free list\n");
    if (again)
      kfree(again);
    return;
  }
  if ((n = krefcount(again)) != 1) {
    printk("kreftest: a page from kalloc() has count %d, want 1\n", n);
    kfree(again);
    return;
  }
  kfree(again);
  printk("kreftest: ok\n");
}

#ifdef PTE_COW
// One page of a page table after uvmcopy(): is it the parent's page pa,
// with the flags a copy-on-write fork gives it? 1 if so; else print
// what is wrong and give 0.
static int
cowmapcheck(pagetable_t pt, char *who, uint64 va, char *pa, int writable)
{
  pte_t *pte = walk(pt, va, 0);

  if (pte == 0 || (*pte & PTE_V) == 0) {
    printk("cowmaptest: the %s has no page at va 0x%lx, want the parent's page\n", who, va);
    return 0;
  }
  if (PTE2PA(*pte) != (uint64)pa) {
    printk("cowmaptest: the %s's page at va 0x%lx is pa 0x%lx, want the parent's page 0x%lx\n",
           who, va, PTE2PA(*pte), (uint64)pa);
    return 0;
  }
  if ((*pte & (PTE_R | PTE_U)) != (PTE_R | PTE_U)) {
    printk("cowmaptest: the %s's pte at va 0x%lx lost R or U\n", who, va);
    return 0;
  }
  if (writable) {
    if (*pte & PTE_W) {
      printk("cowmaptest: the %s's pte for the writable page at va 0x%lx still has W, "
             "want W clear and PTE_COW set\n", who, va);
      return 0;
    }
    if ((*pte & PTE_COW) == 0) {
      printk("cowmaptest: the %s's pte for the writable page at va 0x%lx has no PTE_COW\n", who, va);
      return 0;
    }
  } else {
    if (*pte & (PTE_W | PTE_COW)) {
      printk("cowmaptest: the %s's pte for the read-only page at va 0x%lx has %s, "
             "want it shared read-only, as it was\n", who, va, (*pte & PTE_W) ? "W" : "PTE_COW");
      return 0;
    }
    if ((*pte & PTE_X) == 0) {
      printk("cowmaptest: the %s's pte for the read-only page at va 0x%lx lost X\n", who, va);
      return 0;
    }
  }
  return 1;
}
#endif

// Checkpoint 2: uvmcopy() shares the parent's pages. A made-up parent:
// va 0 a read-only, executable page (like a program's code), va 0x1000
// and 0x3000 writable pages, and nothing at va 0x2000 (a lazy page that
// was never touched).
static void
cowmaptest(void)
{
#ifndef PTE_COW
  printk("cowmaptest: no PTE_COW in kernel/riscv.h yet\n");
#else
  uint64 sz = 4 * PGSIZE;
  uint64 va[3] = {0, PGSIZE, 3 * PGSIZE};
  int writable[3] = {0, 1, 1};
  char *pa[3];
  pagetable_t old = uvmcreate(), new = uvmcreate();
  int i, n;

  if (old == 0 || new == 0) {
    printk("cowmaptest: uvmcreate() failed\n");
    return;
  }
  for (i = 0; i < 3; i++) {
    if ((pa[i] = kalloc()) == 0 ||
        mappages(old, va[i], PGSIZE, (uint64)pa[i],
                 writable[i] ? PTE_R | PTE_W | PTE_U : PTE_R | PTE_X | PTE_U) != 0) {
      printk("cowmaptest: could not build the parent's page table\n");
      return;
    }
  }
  if (uvmcopy(old, new, sz) != 0) {
    printk("cowmaptest: uvmcopy() failed\n");
    return;
  }
  for (i = 0; i < 3; i++) {
    if (!cowmapcheck(new, "child", va[i], pa[i], writable[i]) ||
        !cowmapcheck(old, "parent", va[i], pa[i], writable[i]))
      return;
    if ((n = krefcount(pa[i])) != 2) {
      printk("cowmaptest: after uvmcopy() the page at va 0x%lx has count %d, want 2\n", va[i], n);
      return;
    }
  }
  pte_t *pte = walk(new, 2 * PGSIZE, 0);
  if (pte && (*pte & PTE_V)) {
    printk("cowmaptest: the child has a page at va 0x2000, where the parent has none\n");
    return;
  }
  uvmfree(new, sz);
  for (i = 0; i < 3; i++) {
    if ((n = krefcount(pa[i])) != 1) {
      printk("cowmaptest: after the child's uvmfree() the page at va 0x%lx has count %d, want 1\n",
             va[i], n);
      return;
    }
  }
  uvmfree(old, sz);
  for (i = 0; i < 3; i++) {
    if ((n = krefcount(pa[i])) != 0) {
      printk("cowmaptest: after the parent's uvmfree() too the page at va 0x%lx has count %d, want 0\n",
             va[i], n);
      return;
    }
  }
  printk("cowmaptest: ok\n");
#endif
}

// start() jumps here in supervisor mode on all CPUs.
void
main()
{
  if (cpuid() == 0) {
    consoleinit();
    printkinit();
    printk("\n");
    printk("xv6 kernel is booting\n");
    printk("\n");
    kinit();            // physical page allocator
    kreftest();         // course test: checkpoint 1
    cowmaptest();       // course test: checkpoint 2
    kvminit();          // create kernel page table
    kvminithart();      // turn on paging
    procinit();         // process table
    trapinit();         // trap vectors
    trapinithart();     // install kernel trap vector
    plicinit();         // set up interrupt controller
    plicinithart();     // ask PLIC for device interrupts
    binit();            // buffer cache
    iinit();            // inode table
    fileinit();         // file table
    virtio_disk_init(); // emulated hard disk
    userinit();         // first user process

    __atomic_store_n(&started, 1, __ATOMIC_RELEASE);
  } else {
    while (__atomic_load_n(&started, __ATOMIC_ACQUIRE) == 0)
      ;

    printk("hart %d starting\n", cpuid());
    kvminithart();  // turn on paging
    trapinithart(); // install kernel trap vector
    plicinithart(); // ask PLIC for device interrupts
  }

  scheduler();
}
