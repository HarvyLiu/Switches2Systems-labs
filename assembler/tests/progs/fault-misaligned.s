# fault-misaligned: a word load from an address that is not a multiple of 4
# (emu-devices-project). The course simulator requires aligned accesses, so
# this is a fault: the lw does not run, and the dump shows the machine just
# before it, with the PC on the lw.
# covers: faults
# title: fault: a misaligned lw
# status: fault
    li    x5, 0x20002           # lui + addi
    li    x6, 1
    lw    x6, 0(x5)             # misaligned: faults
    li    x7, 2                 # never runs
# expect: x6 = 1
# expect: x7 = 0
# expect: pc = 0x0001000c
