/*
 * csr.h: the CSRs and instructions this lab needs, as small C helpers.
 * Part 19's csr.h (labs/_board), with MIE_MTIE, CAUSE_BOARD, irq_off() and
 * irq_on() added for the timer tick, the board's devices and main's sleep,
 * as in the interrupt-io lab.
 *
 * C has no way to name a CSR, so each helper puts one instruction into the
 * C code: GCC copies the string after __asm__ into its assembly output,
 * with a register for %0. Read each one as that instruction; you need not
 * write any of them. They need -march=rv32im_zicsr (the Zicsr extension).
 *
 * wfi() tells GCC nothing about memory, on purpose: GCC may assume that wfi
 * reads and writes no memory, exactly as it would for a nop. So a variable
 * that an interrupt handler changes while main sleeps must be volatile, or
 * main may never load it again.
 */
#ifndef CSR_H
#define CSR_H

#include <stdint.h>

#define MSTATUS_MIE (1u << 3)          /* mstatus.MIE: interrupts on */
#define MIE_MTIE    (1u << 7)          /* mie.MTIE: the timer interrupt may come */
#define MIE_MEIE    (1u << 11)         /* mie.MEIE: the external interrupt may come */

#define MCAUSE_INTERRUPT (1u << 31)    /* the top bit: it was an interrupt */
#define CAUSE_TIMER 7u                 /* machine timer interrupt */
#define CAUSE_KEY   11u                /* machine external interrupt (Part 19's name) */
/* The board has no keyboard: there, machine external interrupt 11 means "a
 * board device asks" (the GPIO pins or the UART), so this lab calls it: */
#define CAUSE_BOARD 11u

/* csrr: read mcause. */
static inline uint32_t read_mcause(void) {
  uint32_t v;
  __asm__ volatile ("csrr %0, mcause" : "=r"(v));
  return v;
}

/* csrw: point mtvec at the trap entry (Direct mode: the low two bits are 0). */
static inline void write_mtvec(void (*entry)(void)) {
  __asm__ volatile ("csrw mtvec, %0" : : "r"(entry));
}

/* csrs: set bits in mie, or in mstatus. */
static inline void set_mie(uint32_t bits) {
  __asm__ volatile ("csrs mie, %0" : : "r"(bits));
}
static inline void set_mstatus(uint32_t bits) {
  __asm__ volatile ("csrs mstatus, %0" : : "r"(bits));
}

/* csrc mstatus: interrupts off (mstatus.MIE = 0), and csrs: on again.
 * Between the two, no handler can run. "memory" tells GCC that memory may
 * change here, so it keeps every load and store on the side of the
 * instruction where the C code puts it. */
static inline void irq_off(void) {
  __asm__ volatile ("csrc mstatus, %0" : : "r"(MSTATUS_MIE) : "memory");
}
static inline void irq_on(void) {
  __asm__ volatile ("csrs mstatus, %0" : : "r"(MSTATUS_MIE) : "memory");
}

/* wfi: wait for an interrupt. It may also return at once, for no reason.
 * It wakes for a pending interrupt even while mstatus.MIE is 0; the
 * handler then runs as soon as irq_on() sets MIE again. */
static inline void wfi(void) {
  __asm__ volatile ("wfi");
}

#endif
