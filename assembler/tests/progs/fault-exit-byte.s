# fault-exit-byte: a byte store to EXIT (Part 17). The exit device takes a
# whole word, stored with sw; a narrower store to it is a fault, the same as
# in the browser simulator.
# covers: exit
# title: fault: a byte store to EXIT
# status: fault
    li    x5, 0xFFFF000C        # EXIT
    li    x6, 3
    sb    x6, 0(x5)             # not a whole word: faults
# expect: x6 = 3
# expect: pc = 0x0001000c
