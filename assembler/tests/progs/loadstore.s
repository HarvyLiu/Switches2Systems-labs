# loadstore: every load and store, little-endian (emu-memory). The byte at the
# lowest address is the lowest byte of a word. lb and lh copy the top bit of
# the byte or halfword into the upper bits (sign extension); lbu and lhu fill
# them with zeros. sb and sh store only the low 8 or 16 bits of a register.
# covers: memory
# title: lb, lbu, lh, lhu, lw, sb, sh, sw; little-endian
    la    x1, bytes
    lb    x3, 0(x1)             # 0x80: negative as a signed byte
    lbu   x4, 0(x1)
    lb    x5, 1(x1)             # 0x7f: positive
    lb    x6, 2(x1)             # 0xff = -1
    lbu   x7, 2(x1)
    lw    x8, 0(x1)             # the four bytes as one word, little-endian

    la    x9, halves
    lh    x10, 0(x9)            # 0x8000: negative as a signed halfword
    lhu   x11, 0(x9)
    lh    x12, 2(x9)            # 0x7fff: positive

    la    x13, word
    lbu   x14, 0(x13)           # the lowest byte of 0x12345678
    lbu   x15, 3(x13)           # the highest byte
    lhu   x16, 2(x13)           # the upper halfword

    la    x17, buf
    sw    x8, 0(x17)
    sb    x3, 4(x17)            # only the low byte, 0x80
    sb    x0, 5(x17)
    sh    x10, 6(x17)           # only the low halfword, 0x8000
    lw    x18, 4(x17)           # bytes 80 00 00 80

    sb    x5, 8(x17)            # 7f
    sb    x6, 9(x17)            # ff
    sh    x12, 10(x17)          # ff 7f
    lw    x19, 8(x17)

    addi  x20, x17, 16          # negative offsets
    lw    x21, -16(x20)
    lhu   x22, -14(x20)         # bytes 2 and 3 of the first word: ff 01
    lb    x23, -13(x20)
    lw    x24, 12(x17)          # .space is zero

.data
bytes:  .byte 0x80, 0x7f, 0xff, 0x01
halves: .half 0x8000, 0x7fff
word:   .word 0x12345678
buf:    .space 16
# expect: x3 = 0xffffff80
# expect: x4 = 0x00000080
# expect: x5 = 0x0000007f
# expect: x6 = 0xffffffff
# expect: x7 = 0x000000ff
# expect: x8 = 0x01ff7f80
# expect: x10 = 0xffff8000
# expect: x11 = 0x00008000
# expect: x12 = 0x00007fff
# expect: x14 = 0x00000078
# expect: x15 = 0x00000012
# expect: x16 = 0x00001234
# expect: x18 = 0x80000080
# expect: x19 = 0x7fffff7f
# expect: x21 = 0x01ff7f80
# expect: x22 = 0x000001ff
# expect: x23 = 0x00000001
# expect: x24 = 0
