#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

//
// the riscv Platform Level Interrupt Controller (PLIC).
//

void
plicinit(void)
{
  // set desired IRQ priorities non-zero (otherwise disabled).
  *(volatile uint32 *)(PLIC + UART0_IRQ * 4) = 1;
  *(volatile uint32 *)(PLIC + VIRTIO0_IRQ * 4) = 1;
}

void
plicinithart(void)
{
  int hart = cpuid();

  // set enable bits for this hart's S-mode
  // for the uart and virtio disk.
  *(volatile uint32 *)PLIC_SENABLE(hart) =
    (1 << UART0_IRQ) | (1 << VIRTIO0_IRQ);

  // set this hart's S-mode priority threshold to 0.
  *(volatile uint32 *)PLIC_SPRIORITY(hart) = 0;
}

// ask the PLIC what interrupt we should serve.
int
plic_claim(void)
{
  int hart = cpuid();
  int irq = *(volatile uint32 *)PLIC_SCLAIM(hart);
  return irq;
}

// tell the PLIC we've served this IRQ.
void
plic_complete(int irq)
{
  int hart = cpuid();
  *(volatile uint32 *)PLIC_SCLAIM(hart) = irq;
}

// ---------------------------------------------------------------- lab
// Interrupt counters, one per PLIC source number (UART0_IRQ is 10,
// VIRTIO0_IRQ is 1). devintr() in kernel/trap.c should add 1 to
// irqcounts[irq] for each interrupt it serves, holding irqlock: every
// hart takes device interrupts, and intrcount() may read on another.

#include "spinlock.h"

struct spinlock irqlock = { 0, "irq", 0 }; // as initlock() would set it
uint64 irqcounts[NIRQ];

// the count for PLIC source irq, or -1 if there is no such counter.
int
intrcount(int irq)
{
  uint64 n;

  if (irq < 0 || irq >= NIRQ)
    return -1;
  acquire(&irqlock);
  n = irqcounts[irq];
  release(&irqlock);
  return n;
}
