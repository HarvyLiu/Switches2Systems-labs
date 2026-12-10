# alu: RV32I arithmetic, logic and compares (emu-alu). Each result has its
# own register, so the register dump shows them all. Sums wrap around: compute
# on uint32_t in C, because signed overflow is undefined behavior there.
# covers: alu
# title: RV32I arithmetic, logic and compares; wraparound
    li    x1, 0x7fffffff        # INT_MAX (li makes lui + addi)
    addi  x3, x1, 1             # wraps around to INT_MIN
    add   x4, x1, x1
    sub   x5, x0, x1            # -INT_MAX
    sub   x6, x3, x1            # INT_MIN - INT_MAX wraps around to 1
    li    x7, -5
    slt   x8, x7, x0            # signed: -5 < 0
    sltu  x9, x7, x0            # unsigned: 0xfffffffb < 0 is false
    sltu  x10, x0, x7           # unsigned: 0 < 0xfffffffb
    slti  x11, x7, -4           # -5 < -4
    sltiu x12, x7, -4           # the immediate is sign-extended, then compared unsigned
    sltiu x13, x1, -1           # 0x7fffffff < 0xffffffff
    slti  x14, x1, -1           # INT_MAX < -1 is false
    xor   x15, x7, x1
    or    x16, x7, x1
    and   x17, x7, x1
    xori  x18, x7, -1           # xori with -1 flips every bit
    ori   x19, x0, -2048        # the immediate is sign-extended
    andi  x20, x1, 0x7ff
    lui   x21, 0xfffff
    auipc x22, 0                # the address of this auipc
    addi  x23, x0, 2047
    addi  x24, x23, -2048
    add   x0, x1, x1            # x0 ignores writes
    sub   x25, x7, x7
    addi  x26, x0, -2048
    sub   x27, x26, x1          # -2048 - INT_MAX wraps around
# expect: x1 = 0x7fffffff
# expect: x3 = 0x80000000
# expect: x4 = 0xfffffffe
# expect: x5 = 0x80000001
# expect: x6 = 1
# expect: x7 = 0xfffffffb
# expect: x8 = 1
# expect: x9 = 0
# expect: x10 = 1
# expect: x11 = 1
# expect: x12 = 1
# expect: x13 = 1
# expect: x14 = 0
# expect: x15 = 0x80000004
# expect: x16 = 0xffffffff
# expect: x17 = 0x7ffffffb
# expect: x18 = 0x00000004
# expect: x19 = 0xfffff800
# expect: x20 = 0x000007ff
# expect: x21 = 0xfffff000
# expect: x22 = 0x00010054
# expect: x23 = 0x000007ff
# expect: x24 = 0xffffffff
# expect: x0 = 0
# expect: x25 = 0
# expect: x26 = 0xfffff800
# expect: x27 = 0x7ffff801
