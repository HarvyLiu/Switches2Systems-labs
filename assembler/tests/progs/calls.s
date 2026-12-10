# calls: jal and jalr (emu-control). A call is jal with ra (x1) as the link
# register, and ret is jalr x0, 0(ra). jalr can also call through a register,
# with an offset, and jal can link into another register. jalr clears bit 0
# of the target address. No loads or stores: the control checkpoint comes
# before the memory one, so six_times keeps ra in a register, not on the
# stack (recursion.s uses the stack).
# covers: control
# title: jal and jalr: calls, links, offsets, bit 0 cleared
_start:
    li    a0, 5
    call  double                # jal ra, double
    mv    s1, a0                # double(5)

    la    t0, triple
    li    a0, 4
    jalr  ra, 0(t0)             # call through a register
    mv    s2, a0                # triple(4)

    la    t0, plus_two
    li    a0, 4
    jalr  ra, 4(t0)             # an offset of 4 skips plus_two's first addi
    mv    s3, a0                # 4 + 1

    li    a0, 7
    jal   t1, inc_t1            # link into t1, not ra
    mv    s4, a0                # 7 + 1

    li    a0, 3
    call  six_times             # calls double, then triple: keeps ra in s8
    mv    s5, a0                # 3 * 6

    la    t2, after
    addi  t2, t2, 1             # an odd address: jalr clears bit 0
    jalr  x0, 0(t2)
    li    s6, 99                # skipped
after:
    li    s7, 1
    j     end

# double(a0) = 2 * a0
double:
    add   a0, a0, a0
    ret

# triple(a0) = 3 * a0
triple:
    slli  t3, a0, 1
    add   a0, a0, t3
    ret

# plus_two(a0) = a0 + 2. Entered 4 bytes in, it adds only 1.
plus_two:
    addi  a0, a0, 1
    addi  a0, a0, 1
    ret

# inc_t1(a0) = a0 + 1, returning through t1
inc_t1:
    addi  a0, a0, 1
    jalr  x0, 0(t1)

# six_times(a0) = triple(double(a0)). Its own calls overwrite ra, so it
# copies its return address to s8 first and returns through s8.
six_times:
    mv    s8, ra
    call  double
    call  triple
    jalr  x0, 0(s8)
end:
# expect: s1 = 10
# expect: s2 = 12
# expect: s3 = 5
# expect: s4 = 8
# expect: s5 = 18
# expect: s6 = 0
# expect: s7 = 1
# expect: sp = 0x00080000
