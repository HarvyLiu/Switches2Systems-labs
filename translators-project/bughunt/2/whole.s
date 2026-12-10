# whole.s: the friend's whole program, one file: their startup (it has no
# putchar, so main cannot print), then what s2cc made of prog.c.
    .text
    .globl _start
_start:
    call  main
    li    t0, 0xFFFF000C        # EXIT
    sw    a0, 0(t0)
.Lhalt:
    j     .Lhalt
    .text
    .globl main
main:
    addi sp, sp, -16
    sw ra, 12(sp)
    sw s0, 8(sp)
    addi s0, sp, 16
    li a0, 0
    sw a0, -12(s0)
    li a0, 0
    sw a0, -16(s0)
.Ltop0:
    lw a0, -16(s0)
    addi sp, sp, -16
    sw a0, 0(sp)
    li a0, 10
    lw t0, 0(sp)
    addi sp, sp, 16
    slt a0, t0, a0
    beqz a0, .Lbreak0
    lw a0, -12(s0)
    addi sp, sp, -16
    sw a0, 0(sp)
    li a0, 3000
    lw t0, 0(sp)
    addi sp, sp, 16
    add a0, t0, a0
    sw a0, -12(s0)
.Lcontinue0:
    lw a0, -16(s0)
    addi sp, sp, -16
    sw a0, 0(sp)
    li a0, 1
    lw t0, 0(sp)
    addi sp, sp, 16
    add a0, t0, a0
    sw a0, -16(s0)
    j .Ltop0
.Lbreak0:
    lw a0, -12(s0)
    addi sp, sp, -16
    sw a0, 0(sp)
    li a0, 1000
    lw t0, 0(sp)
    addi sp, sp, 16
    div a0, t0, a0
    j .Lreturn_main
    li a0, 0
.Lreturn_main:
    lw ra, 12(sp)
    lw s0, 8(sp)
    addi sp, sp, 16
    ret
