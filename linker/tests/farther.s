# farther.s: 600 nops, then a jump back to far.s.
    .text
    .fill 600, 4, 0x00000013
    .globl far_two
far_two:
    j     back              # backward, into far.s
