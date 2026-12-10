# fault-text-write: a store into the program's own code (emu-devices-project).
# The text region is read-only, so this is a fault.
# covers: faults
# title: fault: a store into the text
# status: fault
    lui   x5, 0x10              # x5 = 0x00010000, the first instruction
    sw    x0, 4(x5)             # would overwrite this sw: faults
# expect: x5 = 0x00010000
# expect: pc = 0x00010004
