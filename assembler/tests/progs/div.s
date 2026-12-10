# div: divide and remainder (emu-memory). Division rounds toward zero and the
# remainder has the sign of the dividend. RISC-V defines the cases that are
# undefined behavior in C, and nothing traps:
#   x / 0 sets every bit (-1, or 0xffffffff unsigned), and x % 0 is x;
#   INT_MIN / -1 is INT_MIN, and INT_MIN % -1 is 0.
# covers: m-ext
# title: div, divu, rem, remu: by zero and INT_MIN / -1
    li    x1, 7
    li    x3, -7
    li    x4, 2
    li    x5, -2
    li    x6, 0x80000000        # INT_MIN
    li    x7, -1
    div   x8, x1, x4            # 7 / 2
    div   x9, x3, x4            # -7 / 2 rounds toward zero
    rem   x10, x3, x4           # the sign of the dividend
    rem   x11, x1, x5
    divu  x12, x3, x4           # 0xfffffff9 / 2
    remu  x13, x3, x4
    div   x14, x1, x0           # divide by zero
    divu  x15, x1, x0
    rem   x16, x3, x0
    remu  x17, x3, x0
    div   x18, x6, x7           # INT_MIN / -1 overflows
    rem   x19, x6, x7
    divu  x20, x6, x7           # unsigned: nothing overflows
    remu  x21, x6, x7
    div   x22, x6, x4
# expect: x8 = 3
# expect: x9 = 0xfffffffd
# expect: x10 = 0xffffffff
# expect: x11 = 1
# expect: x12 = 0x7ffffffc
# expect: x13 = 1
# expect: x14 = 0xffffffff
# expect: x15 = 0xffffffff
# expect: x16 = 0xfffffff9
# expect: x17 = 0xfffffff9
# expect: x18 = 0x80000000
# expect: x19 = 0
# expect: x20 = 0
# expect: x21 = 0x80000000
# expect: x22 = 0xc0000000
