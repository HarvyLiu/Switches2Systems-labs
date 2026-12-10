# far.s: branches and jumps whose offsets need bit 11 or more: inside this
# file (over 600 nops) and to farther.s. far_test(0) returns 3.
    .text
    .globl far_test, back
far_test:
    beqz  a0, .Lone         # forward, inside this file
    j     far_two           # forward, into farther.s
back:
    li    a0, 3
    ret
    .fill 600, 4, 0x00000013
.Lone:
    beqz  a0, back          # backward, inside this file
    j     back
