# whole.s: the friend's whole program in one file, the file their assembler read.
    .text
    .globl main
main:
    addi sp, sp, -16
    sw ra, 12(sp)
    sw s0, 8(sp)
    addi s0, sp, 16
    li a0, 79
    addi sp, sp, -16
    sw a0, 0(sp)
    lw a0, 0(sp)
    addi sp, sp, 16
    call putchar
    li a0, 75
    addi sp, sp, -16
    sw a0, 0(sp)
    lw a0, 0(sp)
    addi sp, sp, 16
    call putchar
    li a0, 10
    addi sp, sp, -16
    sw a0, 0(sp)
    lw a0, 0(sp)
    addi sp, sp, 16
    call putchar
    li a0, 5
    j .Lreturn_main
    li a0, 0
.Lreturn_main:
    lw ra, 12(sp)
    lw s0, 8(sp)
    addi sp, sp, 16
    ret
# crt0.s: the startup file (crt0 is the traditional name). It goes first
# in the one file s2as reads (cat crt0.s prog.s > whole.s), so _start is
# at 0x00010000, where the emulator starts. There is no linker, so there
# are no linker symbols: the addresses are written out.
    .text
    .globl _start
_start:
    li    sp, 0x80000           # the stack top (__stack_top in link.ld)
    call  main
    li    t0, 0xFFFF000C        # EXIT
    sw    a0, 0(t0)             # main's result is the exit code
.Lhalt:
    j     .Lhalt                # not reached: the store stops the machine

# int putchar(int c): print the byte c on the console, and return c.
    .globl putchar
putchar:
    li    t0, 0xFFFF0000        # CONSOLE_OUT
    sb    a0, 0(t0)
    ret
