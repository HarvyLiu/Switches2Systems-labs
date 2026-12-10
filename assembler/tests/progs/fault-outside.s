# fault-outside: a store past the end of RAM (emu-devices-project). RAM is
# 0x00000000 to 0x0007ffff, and nothing is at 0x00080000, so this is a fault.
# covers: faults
# title: fault: a store past the end of RAM
# status: fault
    li    x5, 0x80000
    li    x6, 7
    sw    x6, 0(x5)             # outside RAM and the devices: faults
# expect: x6 = 7
# expect: pc = 0x00010008
