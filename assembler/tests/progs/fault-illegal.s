# fault-illegal: a word that is not an RV32IM instruction (emu-decode,
# emu-devices-project). 0xffffffff has opcode 0x7f, which RV32IM does not
# use, so the course disassembler shows it as 'unknown' and the simulator
# stops with a fault before it runs: the dump shows the PC on that word.
# covers: faults
# title: fault: a word that is not an instruction
# status: fault
    li    x5, 7
    .word 0xffffffff            # not an instruction: faults
    li    x6, 9                 # never runs
# expect: pc = 0x00010004
# expect: x5 = 7
# expect: x6 = 0
