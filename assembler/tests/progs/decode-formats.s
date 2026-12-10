# decode-formats: every RV32IM instruction once, in all six formats, except
# ecall and ebreak (they stop the browser simulator: traps come in Part 19).
# covers: decode
# runs-in: memory
# title: every RV32IM instruction but ecall and ebreak
# For emu-decode: compare your disassembler with the course's, word by word.
# Branch and jump targets are printed as absolute addresses.
    lui    x1, 0x12345          # U-type
    auipc  x3, 0                # U-type: x3 = the address of this auipc
    addi   x4, x0, -1           # I-type, negative immediate
    slti   x5, x4, 0
    sltiu  x6, x4, 1
    xori   x7, x4, 0x0f0
    ori    x8, x0, 0x7ff        # the largest I-type immediate
    andi   x9, x4, -2048        # the smallest
    slli   x10, x8, 4           # the shift amount sits where rs2 would be
    srli   x11, x4, 28
    srai   x12, x9, 4           # srai sets bit 30 of the word
    add    x13, x8, x8          # R-type
    sub    x14, x0, x8          # sub sets bit 30 too
    sll    x15, x8, x5
    slt    x16, x14, x0
    sltu   x17, x0, x14
    xor    x18, x8, x13
    srl    x19, x9, x5
    sra    x20, x9, x5
    or     x21, x8, x1
    and    x22, x1, x4
    fence
    mul    x23, x8, x8          # R-type, funct7 = 1: the M extension
    mulh   x24, x4, x4
    mulhsu x25, x4, x4
    mulhu  x26, x4, x4
    div    x27, x14, x8
    divu   x28, x4, x8
    rem    x29, x14, x5
    remu   x30, x4, x8
    lui    x31, 0x20            # x31 = 0x00020000, the start of the data
    sw     x8, 0(x31)           # S-type
    sh     x14, 4(x31)
    sb     x4, 6(x31)
    lw     x7, 0(x31)           # I-type loads
    lh     x10, 4(x31)
    lhu    x11, 4(x31)
    lb     x12, 6(x31)
    lbu    x13, 6(x31)
    beq    x0, x0, b1           # B-type, forward; every branch here is taken
    addi   x0, x0, 0
b1: bne    x4, x0, b2
    addi   x0, x0, 0
b2: blt    x4, x0, b3
    addi   x0, x0, 0
b3: bge    x0, x4, b4
    addi   x0, x0, 0
b4: bltu   x0, x4, b5
    addi   x0, x0, 0
b5: bgeu   x4, x0, b6
    addi   x0, x0, 0
b6: jal    x1, func             # J-type
    jal    x0, end
func:
    jalr   x0, 0(x1)            # I-type jump: back to the instruction after the jal
end:
# expect: x1 = 0x000100d0
# expect: x3 = 0x00010004
# expect: x4 = 0xffffffff
# expect: x5 = 1
# expect: x6 = 0
# expect: x7 = 0x000007ff
# expect: x8 = 0x000007ff
# expect: x9 = 0xfffff800
# expect: x10 = 0xfffff801
# expect: x11 = 0x0000f801
# expect: x12 = 0xffffffff
# expect: x13 = 0x000000ff
# expect: x14 = 0xfffff801
# expect: x15 = 0x00000ffe
# expect: x16 = 1
# expect: x17 = 1
# expect: x18 = 0x00000801
# expect: x19 = 0x7ffffc00
# expect: x20 = 0xfffffc00
# expect: x21 = 0x123457ff
# expect: x22 = 0x12345000
# expect: x23 = 0x003ff001
# expect: x24 = 0
# expect: x25 = 0xffffffff
# expect: x26 = 0xfffffffe
# expect: x27 = 0xffffffff
# expect: x28 = 0x00200400
# expect: x29 = 0
# expect: x30 = 0x000003ff
# expect: x31 = 0x00020000
