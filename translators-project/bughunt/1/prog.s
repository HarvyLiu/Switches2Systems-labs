    .text
    .globl main
main:
    addi sp, sp, -32
    sw ra, 28(sp)
    sw s0, 24(sp)
    addi s0, sp, 32
    li a0, 0
    sw a0, -12(s0)
    li a0, 1
    sw a0, -16(s0)
.Ltop0:
    lw a0, -16(s0)
    addi sp, sp, -16
    sw a0, 0(sp)
    li a0, 4
    lw t0, 0(sp)
    addi sp, sp, 16
    slt a0, a0, t0
    xori a0, a0, 1
    beqz a0, .Lbreak0
    li a0, 1
    sw a0, -20(s0)
.Ltop1:
    lw a0, -20(s0)
    addi sp, sp, -16
    sw a0, 0(sp)
    li a0, 10
    lw t0, 0(sp)
    addi sp, sp, 16
    slt a0, a0, t0
    xori a0, a0, 1
    beqz a0, .Lbreak1
    lw a0, -20(s0)
    addi sp, sp, -16
    sw a0, 0(sp)
    lw a0, -16(s0)
    lw t0, 0(sp)
    addi sp, sp, 16
    slt a0, a0, t0
    beqz a0, .Lend2
    j .Lbreak0
.Lend2:
    li a0, 42
    addi sp, sp, -16
    sw a0, 0(sp)
    lw a0, 0(sp)
    addi sp, sp, 16
    call putchar
    lw a0, -12(s0)
    addi sp, sp, -16
    sw a0, 0(sp)
    li a0, 1
    lw t0, 0(sp)
    addi sp, sp, 16
    add a0, t0, a0
    sw a0, -12(s0)
.Lcontinue1:
    lw a0, -20(s0)
    addi sp, sp, -16
    sw a0, 0(sp)
    li a0, 1
    lw t0, 0(sp)
    addi sp, sp, 16
    add a0, t0, a0
    sw a0, -20(s0)
    j .Ltop1
.Lbreak1:
    li a0, 10
    addi sp, sp, -16
    sw a0, 0(sp)
    lw a0, 0(sp)
    addi sp, sp, 16
    call putchar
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
    j .Lreturn_main
    li a0, 0
.Lreturn_main:
    lw ra, 28(sp)
    lw s0, 24(sp)
    addi sp, sp, 32
    ret
