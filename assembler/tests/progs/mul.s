# mul: the M extension's four multiplies (emu-memory). mul gives the low 32
# bits of the product; mulh, mulhsu and mulhu give the high 32 bits of the
# 64-bit product, with both, only the first, or neither operand signed.
# covers: m-ext
# title: mul, mulh, mulhsu, mulhu
    li     x1, -2               # 0xfffffffe
    li     x3, 3
    li     x4, 0x80000000       # INT_MIN
    li     x5, -1
    mul    x6, x1, x3           # -6
    mulh   x7, x1, x3           # -6 as 64 bits: the high half is all ones
    mulhu  x8, x1, x3           # 0xfffffffe * 3 = 0x2_fffffffa
    mulhsu x9, x1, x3           # signed -2 * unsigned 3
    mulhsu x10, x3, x1          # signed 3 * unsigned 0xfffffffe
    mul    x11, x4, x5          # INT_MIN * -1: the low half is INT_MIN again
    mulh   x12, x4, x5          # +2^31 fits in the low half
    mulhu  x13, x4, x5          # 0x80000000 * 0xffffffff = 0x7fffffff_80000000
    mulhsu x14, x4, x5          # -2^31 * (2^32 - 1) = 0x80000000_80000000
    mulh   x15, x4, x4          # 2^62
    mulhu  x16, x5, x5          # (2^32 - 1)^2 = 0xfffffffe_00000001
    mulh   x17, x5, x5          # (-1) * (-1) = 1
    li     x18, 100000
    mul    x19, x18, x18        # 10^10 = 0x2_540be400
    mulhu  x20, x18, x18
# expect: x6 = 0xfffffffa
# expect: x7 = 0xffffffff
# expect: x8 = 2
# expect: x9 = 0xffffffff
# expect: x10 = 2
# expect: x11 = 0x80000000
# expect: x12 = 0
# expect: x13 = 0x7fffffff
# expect: x14 = 0x80000000
# expect: x15 = 0x40000000
# expect: x16 = 0xfffffffe
# expect: x17 = 0
# expect: x19 = 0x540be400
# expect: x20 = 2
