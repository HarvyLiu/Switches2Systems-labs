# reach.s: branches and jumps near the ends of their ranges, so that every
# immediate bit is 1 somewhere and 0 somewhere. Compared as bytes only: it
# is not meant to run (.space in the text is zero bytes, not instructions).
_start:
    beq  a0, a1, b2048       # +2048: imm[11] is 1, imm[12] is 0
    .space 2044
b2048:
    bne  a0, a1, b4092       # +4092: the farthest forward a word-aligned branch reaches
    .space 4088
b4092:
    nop
back4092:
    .space 4092
    blt  a0, a1, back4092    # -4092: imm[12] is 1, imm[11] is 0
    jal  ra, j32k            # +0x8000: imm[15] is 1
    .space 0x7ffc
j32k:
    jal  zero, _start        # back to the start: -43008 bytes (-0xa800)
# The pseudo-instructions have the same reach as the instruction they become.
pseudos:
    beqz a0, z2048           # +2048: past addi's 12 bits, inside a branch's reach
    .space 2044
z2048:
    j    j4100               # +4100: past a branch's reach, inside jal's
    .space 4096
j4100:
    call pseudos             # -6148: likewise
back4096:
    .space 2040
back2052:
    .space 2052
    bgt  a0, a1, back2052    # -2052: past 12 bits, backward
    bge  zero, zero, back4096   # -4096: the farthest back a branch reaches
