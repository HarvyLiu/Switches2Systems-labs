# branches: every branch both taken and not taken, signed against unsigned
# (emu-control). -1 is less than 1 as a signed number, but 0xffffffff is more
# than 1 as an unsigned one. x10 counts the tests that went the right way.
# If a branch goes the wrong way, the program jumps to wrong, and x11 is the
# number of that test. At the end x10 = 14 and x11 = 0.
# covers: control
# title: every branch taken and not taken, signed and unsigned
    li    x1, -1                # 0xffffffff
    li    x3, 1
    li    x10, 0                # tests passed
    li    x11, 0                # the test that went wrong (0 = none)

    li    x12, 1
    beq   x3, x3, ok1           # taken
    j     wrong
ok1: addi  x10, x10, 1
    li    x12, 2
    beq   x1, x3, wrong         # not taken
    addi  x10, x10, 1

    li    x12, 3
    bne   x1, x3, ok3           # taken
    j     wrong
ok3: addi  x10, x10, 1
    li    x12, 4
    bne   x3, x3, wrong         # not taken
    addi  x10, x10, 1

    li    x12, 5
    blt   x1, x3, ok5           # taken: -1 < 1 signed
    j     wrong
ok5: addi  x10, x10, 1
    li    x12, 6
    blt   x3, x1, wrong         # not taken
    addi  x10, x10, 1

    li    x12, 7
    bge   x3, x1, ok7           # taken: 1 >= -1 signed
    j     wrong
ok7: addi  x10, x10, 1
    li    x12, 8
    bge   x1, x3, wrong         # not taken
    addi  x10, x10, 1

    li    x12, 9
    bltu  x3, x1, ok9           # taken: 1 < 0xffffffff unsigned
    j     wrong
ok9: addi  x10, x10, 1
    li    x12, 10
    bltu  x1, x3, wrong         # not taken
    addi  x10, x10, 1

    li    x12, 11
    bgeu  x1, x3, ok11          # taken: 0xffffffff >= 1 unsigned
    j     wrong
ok11: addi x10, x10, 1
    li    x12, 12
    bgeu  x3, x1, wrong         # not taken
    addi  x10, x10, 1

    li    x12, 13
    bge   x3, x3, ok13          # taken: equal counts as greater or equal
    j     wrong
ok13: addi x10, x10, 1
    li    x12, 14
    bltu  x3, x3, wrong         # not taken: equal is not less
    addi  x10, x10, 1
    j     end

wrong:
    mv    x11, x12              # remember which test went wrong
end:
# expect: x10 = 14
# expect: x11 = 0
# expect: x12 = 14
