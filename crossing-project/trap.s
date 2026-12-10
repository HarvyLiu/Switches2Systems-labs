# trap.s: the trap entry. mtvec points here, so every trap and interrupt
# starts at trap_entry.
#
# An interrupt can land between any two instructions of main, so every
# register must look untouched when main goes on. trap_handler is an
# ordinary C function: by the calling convention it keeps s0-s11 and sp
# itself, but it may change ra, t0-t6 and a0-a7 (the caller-saved ones).
# So the entry saves exactly those 16 registers, calls the C handler,
# restores them and returns with mret. 16 words are 64 bytes, which keeps
# sp a multiple of 16 at the call.

    .section .text
    .globl trap_entry
    .align 2                    # mtvec needs an address that is a multiple of 4
trap_entry:
    addi  sp, sp, -64
    sw    ra,  0(sp)
    sw    t0,  4(sp)
    sw    t1,  8(sp)
    sw    t2, 12(sp)
    sw    t3, 16(sp)
    sw    t4, 20(sp)
    sw    t5, 24(sp)
    sw    t6, 28(sp)
    sw    a0, 32(sp)
    sw    a1, 36(sp)
    sw    a2, 40(sp)
    sw    a3, 44(sp)
    sw    a4, 48(sp)
    sw    a5, 52(sp)
    sw    a6, 56(sp)
    sw    a7, 60(sp)

    call  trap_handler          # keys.c

    lw    ra,  0(sp)
    lw    t0,  4(sp)
    lw    t1,  8(sp)
    lw    t2, 12(sp)
    lw    t3, 16(sp)
    lw    t4, 20(sp)
    lw    t5, 24(sp)
    lw    t6, 28(sp)
    lw    a0, 32(sp)
    lw    a1, 36(sp)
    lw    a2, 40(sp)
    lw    a3, 44(sp)
    lw    a4, 48(sp)
    lw    a5, 52(sp)
    lw    a6, 56(sp)
    lw    a7, 60(sp)
    addi  sp, sp, 64
    mret                        # an interrupt: mepc is the instruction not yet run
