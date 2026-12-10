# fault-fetch: a jump out of the text (emu-devices-project). The PC must stay
# inside the program's instructions; 0x00030000 is data, so fetching there is
# a fault. The jalr runs, so the dump shows the PC at 0x00030000.
# covers: faults
# title: fault: a jump out of the text
# status: fault
    li    x5, 0x30000
    jalr  x1, 0(x5)             # jumps out of the text
    nop
# expect: pc = 0x00030000
# expect: x1 = 0x00010008
