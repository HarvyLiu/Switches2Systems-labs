# fault-console-read: a load from CONSOLE_OUT (emu-devices-project). The
# console can only be written, so reading it is a fault, the same as in the
# browser simulator.
# covers: faults
# title: fault: a load from CONSOLE_OUT
# status: fault
    li    x5, 0xFFFF0000        # CONSOLE_OUT
    li    x6, 65
    sb    x6, 0(x5)             # writing is fine: prints "A"
    lw    x7, 0(x5)             # reading faults
# console: "A"
# expect: x7 = 0
# expect: pc = 0x0001000c
