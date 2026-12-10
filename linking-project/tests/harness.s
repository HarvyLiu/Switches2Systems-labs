# tests/harness.s: the course's test helpers, in assembly (do not edit).
#
#   check_call(fn, a, b, c, d)  calls fn(a, b, c, d) the way the calling-
#                               convention checker of Part 8 does: marker
#                               values in s0-s11 before the call, then a
#                               check that they and sp came back, and that
#                               fn stored nothing into its caller's frame
#                               (the 16 bytes just above sp at the call).
#   check_call9(fn)             the same for a function of nine arguments:
#                               fn(1, 2, 4, 8, 16, 32, 64, 128, 256), with
#                               the ninth on the stack and other words
#                               above it.
#   scribble()                  writes junk into every register a caller
#                               may not rely on (t0-t6, a0-a7), and counts
#                               a call that arrives with sp not a multiple
#                               of 16. tests/cside.c's square and negate
#                               call it first.
#   weak stand-ins              for every function and table calls.s must
#                               define (the strong and weak rule of the
#                               relocation chapter): a .globl name in
#                               calls.s wins over a .weak one, so a stand-in
#                               is linked only if calls.s has no global
#                               symbol of that name.

    .data
    .globl cc_bad, cc_hi, cc_misaligned
cc_saved_sp:   .word 0
cc_bad:        .word 0   # bit i: s_i changed (i = 0..11); bit 12: sp
                         # changed; bit 13: the caller's frame changed
cc_hi:         .word 0   # a1 after the call (the high word of a 64-bit result)
cc_misaligned: .word 0   # scribble() calls that arrived with sp % 16 != 0

    .text
# One check: set bit \bit of t2 if \reg is not the marker 0x5a5a0000 + \bit.
.macro check reg, bit
    li   t1, 0x5a5a0000 + \bit
    xor  t3, \reg, t1
    snez t3, t3
    slli t3, t3, \bit
    or   t2, t2, t3
.endm

# The caller's s0-s11 and ra, saved in an 80-byte frame: s0-s11 at 16-60,
# ra at 76. The 16 bytes at 0-15 are the guard words, just above the sp
# that fn gets.
.macro enter
    addi sp, sp, -80
    sw   ra, 76(sp)
    sw   s0, 16(sp)
    sw   s1, 20(sp)
    sw   s2, 24(sp)
    sw   s3, 28(sp)
    sw   s4, 32(sp)
    sw   s5, 36(sp)
    sw   s6, 40(sp)
    sw   s7, 44(sp)
    sw   s8, 48(sp)
    sw   s9, 52(sp)
    sw   s10, 56(sp)
    sw   s11, 60(sp)
.endm

.macro leave
    lw   s0, 16(sp)
    lw   s1, 20(sp)
    lw   s2, 24(sp)
    lw   s3, 28(sp)
    lw   s4, 32(sp)
    lw   s5, 36(sp)
    lw   s6, 40(sp)
    lw   s7, 44(sp)
    lw   s8, 48(sp)
    lw   s9, 52(sp)
    lw   s10, 56(sp)
    lw   s11, 60(sp)
    lw   ra, 76(sp)
    addi sp, sp, 80
    ret
.endm

# Record sp, then load the markers into s0-s11.
.macro markers
    la   t1, cc_saved_sp
    sw   sp, 0(t1)
    li   s0, 0x5a5a0000
    li   s1, 0x5a5a0001
    li   s2, 0x5a5a0002
    li   s3, 0x5a5a0003
    li   s4, 0x5a5a0004
    li   s5, 0x5a5a0005
    li   s6, 0x5a5a0006
    li   s7, 0x5a5a0007
    li   s8, 0x5a5a0008
    li   s9, 0x5a5a0009
    li   s10, 0x5a5a000a
    li   s11, 0x5a5a000b
.endm

# After the call: t2 = which s registers changed, bit 12 if sp changed;
# then sp is put back from the record, even if fn did not restore it.
.macro checks
    li   t2, 0
    check s0, 0
    check s1, 1
    check s2, 2
    check s3, 3
    check s4, 4
    check s5, 5
    check s6, 6
    check s7, 7
    check s8, 8
    check s9, 9
    check s10, 10
    check s11, 11
    la   t1, cc_saved_sp
    lw   t1, 0(t1)
    xor  t3, sp, t1
    snez t3, t3
    slli t3, t3, 12
    or   t2, t2, t3
    mv   sp, t1
.endm

# uint32_t check_call(void (*fn)(void), uint32_t a, uint32_t b, uint32_t c, uint32_t d)
    .globl check_call
    .type  check_call, @function
check_call:
    enter
    li   t1, 0x6b6b0000      # the guard words: 0x6b6b0000 to 0x6b6b0003
    sw   t1, 0(sp)
    addi t1, t1, 1
    sw   t1, 4(sp)
    addi t1, t1, 1
    sw   t1, 8(sp)
    addi t1, t1, 1
    sw   t1, 12(sp)
    mv   t0, a0              # fn
    mv   a0, a1
    mv   a1, a2
    mv   a2, a3
    mv   a3, a4
    markers
    jalr ra, 0(t0)           # the call under test
    checks
    li   t1, 0x6b6b0000      # bit 13: a guard word changed
    li   t4, 0
    lw   t3, 0(sp)
    xor  t3, t3, t1
    or   t4, t4, t3
    addi t1, t1, 1
    lw   t3, 4(sp)
    xor  t3, t3, t1
    or   t4, t4, t3
    addi t1, t1, 1
    lw   t3, 8(sp)
    xor  t3, t3, t1
    or   t4, t4, t3
    addi t1, t1, 1
    lw   t3, 12(sp)
    xor  t3, t3, t1
    or   t4, t4, t3
    snez t4, t4
    slli t4, t4, 13
    or   t2, t2, t4
    la   t3, cc_bad
    sw   t2, 0(t3)
    la   t3, cc_hi
    sw   a1, 0(t3)
    leave
    .size check_call, .-check_call

# int32_t check_call9(int32_t (*fn)(int32_t, ... 9 arguments))
    .globl check_call9
    .type  check_call9, @function
check_call9:
    enter
    mv   t0, a0              # fn
    li   t1, 256             # the ninth argument, at 0(sp) at the call
    sw   t1, 0(sp)
    li   t1, 0x400           # other words above it, which fn must not add
    sw   t1, 4(sp)
    li   t1, 0x800
    sw   t1, 8(sp)
    li   t1, 0x1000
    sw   t1, 12(sp)
    li   a0, 1
    li   a1, 2
    li   a2, 4
    li   a3, 8
    li   a4, 16
    li   a5, 32
    li   a6, 64
    li   a7, 128
    markers
    jalr ra, 0(t0)           # the call under test
    checks
    la   t3, cc_bad
    sw   t2, 0(t3)
    leave
    .size check_call9, .-check_call9

# void scribble(void)
    .globl scribble
    .type  scribble, @function
scribble:
    andi t0, sp, 15
    beqz t0, .Laligned
    la   t1, cc_misaligned
    lw   t2, 0(t1)
    addi t2, t2, 1
    sw   t2, 0(t1)
.Laligned:
    li   t0, 0xdead0000
    li   t1, 0xdead0001
    li   t2, 0xdead0002
    li   t3, 0xdead0003
    li   t4, 0xdead0004
    li   t5, 0xdead0005
    li   t6, 0xdead0006
    li   a0, 0xdead000a
    li   a1, 0xdead000b
    li   a2, 0xdead000c
    li   a3, 0xdead000d
    li   a4, 0xdead000e
    li   a5, 0xdead000f
    li   a6, 0xdead0010
    li   a7, 0xdead0011
    ret
    .size scribble, .-scribble

# The weak stand-ins. Each also has a global second name, standin_NAME, so
# tests/test.c can compare addresses: if NAME is still the stand-in,
# calls.s has no global NAME. A stand-in returns 0.
.macro standin name
    .weak  \name
    .globl standin_\name
    .type  \name, @function
\name:
standin_\name:
    li   a0, 0
    li   a1, 0
    ret
    .size \name, .-\name
.endm
    standin sum_words
    standin mul_wide
    standin sum9
    standin sum_squares
    standin map_ints
    standin get_scale
    standin bump_count

    .section .rodata
    .weak  asm_primes
    .globl standin_asm_primes
    .balign 4
asm_primes:
standin_asm_primes:
    .word 0, 0, 0, 0, 0
