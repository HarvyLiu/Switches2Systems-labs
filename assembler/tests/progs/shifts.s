# shifts: the six shift instructions (emu-alu). sll, srl and sra use only the
# low 5 bits of rs2, so a shift by 33 is a shift by 1 and a shift by -1 is a
# shift by 31. In C, shifting by 32 or more is undefined: mask with & 31.
# srl fills with zeros; sra copies the sign bit.
# covers: alu
# title: all six shifts; amounts masked to 5 bits
    li    x1, -16               # 0xfffffff0
    li    x3, 33                # only the low 5 bits count: 1
    li    x4, 63                # 31
    li    x5, 32                # 0
    sll   x6, x1, x3
    srl   x7, x1, x3
    sra   x8, x1, x3
    sra   x9, x1, x4            # a negative number shifted by 31: all ones
    srl   x10, x1, x4
    sll   x11, x1, x5           # a shift by 32 is a shift by 0
    sra   x12, x1, x5
    slli  x13, x1, 31
    srli  x14, x1, 4
    srai  x15, x1, 4
    li    x16, 0x40000000
    sra   x17, x16, x3          # a positive number: sra is like srl
    srai  x18, x16, 30
    li    x19, 1
    sll   x20, x19, x4          # 1 << 31
    sra   x21, x20, x4
    srl   x22, x20, x4
    li    x23, -1
    sll   x24, x19, x23         # -1 & 31 = 31
    srl   x25, x23, x23
    srai  x26, x23, 0
# expect: x6 = 0xffffffe0
# expect: x7 = 0x7ffffff8
# expect: x8 = 0xfffffff8
# expect: x9 = 0xffffffff
# expect: x10 = 1
# expect: x11 = 0xfffffff0
# expect: x12 = 0xfffffff0
# expect: x13 = 0
# expect: x14 = 0x0fffffff
# expect: x15 = 0xffffffff
# expect: x17 = 0x20000000
# expect: x18 = 1
# expect: x20 = 0x80000000
# expect: x21 = 0xffffffff
# expect: x22 = 1
# expect: x24 = 0x80000000
# expect: x25 = 1
# expect: x26 = 0xffffffff
