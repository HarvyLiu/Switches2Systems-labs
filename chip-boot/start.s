# start.s: startup code for the ESP32-C3, in the style of the course's
# labs/bare-metal/start.s (Part 17), plus the two things this chip needs:
#   - .data may be loaded somewhere other than where it runs (direct boot keeps
#     it in flash), so copy it from __data_load to __data_start;
#   - mtvec has only vectored mode (TRM v1.4 Register 1.7: MODE is read-only 1,
#     BASE is aligned to 256 bytes), so point it at a 256-byte-aligned table.
# (From docs/m11-research/probe/start.s, which ran on Wokwi.)

    .section .text.start, "ax"
    .globl _start
_start:
    .option push
    .option norelax
    la    sp, __stack_top

    # copy .data from its load address to its run address (skipped when equal)
    la    t0, __data_load
    la    t1, __data_start
    la    t2, __data_end
    beq   t0, t1, 2f
1:  bgeu  t1, t2, 2f
    lw    t3, 0(t0)
    sw    t3, 0(t1)
    addi  t0, t0, 4
    addi  t1, t1, 4
    j     1b
2:
    # zero .bss
    la    t0, __bss_start
    la    t1, __bss_end
3:  bgeu  t0, t1, 4f
    sw    zero, 0(t0)
    addi  t0, t0, 4
    j     3b
4:
    # mtvec = table address | 1 (vectored)
    la    t0, vector_table
    ori   t0, t0, 1
    csrw  mtvec, t0
    .option pop

    call  main
5:  j     5b

# The vector table: entry 0 for every exception, entry i for CPU interrupt i
# (TRM 1.5.2: trap address = mtvec + 4*i). 4-byte jumps only, so no .option rvc.
    .section .text.vectors, "ax"
    .balign 256
    .globl vector_table
vector_table:
    .option push
    .option norvc
    j     trap_exception
    .rept 31
    j     trap_interrupt
    .endr
    .option pop

# Stand-ins for a program that takes no traps: each one stops here, in a loop.
# A program that takes interrupts defines its own trap_interrupt (and may
# define trap_exception) in C with __attribute__((interrupt("machine"))),
# and the linker uses that one instead of these weak ones.
    .section .text.traps, "ax"
    .weak trap_exception
    .weak trap_interrupt
trap_exception:
trap_interrupt:
6:  j     6b
