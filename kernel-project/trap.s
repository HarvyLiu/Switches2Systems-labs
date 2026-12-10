# trap.s: where a trap from a task arrives, and how the kernel goes back to
# a task (given). Spec facts: RISC-V privileged spec v20260120 (machine.html).
#
# While a task runs, mtvec points at user_vec and mscratch holds the top of
# that task's kernel stack (2.1.1.13: the kernel "can rely on holding a value
# in the mscratch register while the user context is running"). The hardware
# saves only mepc, mcause, mtval and the mstatus trap bits (2.1.1.6.1,
# 2.1.1.14 to 2.1.1.16); every register is still the task's, so the first
# instructions save them all, on a stack the task cannot touch, before any C
# runs:
#
#   user_vec:  csrrw sp, mscratch, sp    sp = the kernel stack, mscratch = the task's sp
#              32 words at the top of the kernel stack: mepc, then x1 to x31
#              (the frame; kernel.h names its slots REG_PC, REG_SP, ...)
#              mtvec = kernel_vec: a trap in the kernel is now a panic
#              a0 = trap(frame): C decides, and answers the frame to run next
#   trap_return(frame):
#              mtvec = user_vec, mepc = frame[REG_PC], x1 to x31 from the
#              frame (sp last), mret: back to U-mode (MPP), at mepc.
#
# trap() must set mscratch to the top of the next task's kernel stack before
# it answers: after the csrrw, mscratch holds the old task's sp. The task's
# own sp is never used by the kernel: "the user's sp cannot be trusted".

    .equ FRAME, 128              # 32 words

    .text
    .globl user_vec, trap_return, kernel_vec
    .balign 4                    # mtvec's low two bits are its mode: 0, direct
user_vec:
    csrrw sp, mscratch, sp
    addi  sp, sp, -FRAME
    sw    x1, 4(sp)
    sw    x3, 12(sp)
    sw    x4, 16(sp)
    sw    x5, 20(sp)
    sw    x6, 24(sp)
    sw    x7, 28(sp)
    sw    x8, 32(sp)
    sw    x9, 36(sp)
    sw    x10, 40(sp)
    sw    x11, 44(sp)
    sw    x12, 48(sp)
    sw    x13, 52(sp)
    sw    x14, 56(sp)
    sw    x15, 60(sp)
    sw    x16, 64(sp)
    sw    x17, 68(sp)
    sw    x18, 72(sp)
    sw    x19, 76(sp)
    sw    x20, 80(sp)
    sw    x21, 84(sp)
    sw    x22, 88(sp)
    sw    x23, 92(sp)
    sw    x24, 96(sp)
    sw    x25, 100(sp)
    sw    x26, 104(sp)
    sw    x27, 108(sp)
    sw    x28, 112(sp)
    sw    x29, 116(sp)
    sw    x30, 120(sp)
    sw    x31, 124(sp)
    csrr  t0, mscratch           # the task's sp
    sw    t0, 8(sp)
    csrr  t0, mepc
    sw    t0, 0(sp)
    la    t0, kernel_vec
    csrw  mtvec, t0
    mv    a0, sp                 # trap(frame); C's stack starts below the frame
    call  trap
    # a0: the frame of the task to run next (perhaps the same one)

trap_return:                     # also called from kmain, for the first entry
    la    t0, user_vec
    csrw  mtvec, t0
    mv    sp, a0
    lw    t0, 0(sp)
    csrw  mepc, t0
    lw    x1, 4(sp)
    lw    x3, 12(sp)
    lw    x4, 16(sp)
    lw    x5, 20(sp)
    lw    x6, 24(sp)
    lw    x7, 28(sp)
    lw    x8, 32(sp)
    lw    x9, 36(sp)
    lw    x10, 40(sp)
    lw    x11, 44(sp)
    lw    x12, 48(sp)
    lw    x13, 52(sp)
    lw    x14, 56(sp)
    lw    x15, 60(sp)
    lw    x16, 64(sp)
    lw    x17, 68(sp)
    lw    x18, 72(sp)
    lw    x19, 76(sp)
    lw    x20, 80(sp)
    lw    x21, 84(sp)
    lw    x22, 88(sp)
    lw    x23, 92(sp)
    lw    x24, 96(sp)
    lw    x25, 100(sp)
    lw    x26, 104(sp)
    lw    x27, 108(sp)
    lw    x28, 112(sp)
    lw    x29, 116(sp)
    lw    x30, 120(sp)
    lw    x31, 124(sp)
    lw    sp, 8(sp)              # the task's own sp, last
    mret                         # to MPP (U) at mepc

    .balign 4
kernel_vec:                      # a trap while the kernel runs (MIE = 0): always a panic
    j     kpanic                 # console.c: print why, and stop the machine
