# start.s: the kernel's startup code (given). It runs first, at 0x00010000,
# in M-mode (link.ld puts .text.start first).
#
# Until the first task runs, mtvec points at kernel_vec (trap.s), so a trap
# in the kernel's own code stops the machine with a message instead of
# running a task's trap handler on a stack nobody set up.

    .section .text.start, "ax"
    .globl _start
_start:
    la    t0, kernel_vec
    csrw  mtvec, t0              # a trap now is a bug in the kernel
    la    sp, __boot_stack_top   # kmain's stack (link.ld)

    la    t0, __bss_start        # zero the kernel's .bss
    la    t1, __bss_end
zero:
    bgeu  t0, t1, zeroed
    sw    zero, 0(t0)
    addi  t0, t0, 4
    j     zero
zeroed:
    call  kmain                  # never returns: it runs the tasks
    j     kpanic
