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
