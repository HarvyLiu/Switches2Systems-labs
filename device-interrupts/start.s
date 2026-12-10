# start.s: the startup code. It runs before main, at 0x00010000, the first
# instruction of the program (link.ld puts .text.start first).
#
#   1. set sp to __stack_top (0x00080000, a multiple of 16, as the RISC-V
#      calling convention wants at every call);
#   2. zero .bss, one word at a time (link.ld aligns both ends to 4);
#   3. call main;
#   4. store main's result to EXIT, which stops the machine;
#   5. if the machine is still running (no exit device), jump to one past
#      the last instruction: the Part 6 stop rule.
#
# .data is not copied: the loader already put it at its address.

    .section .text.start, "ax"
    .globl _start
_start:
    la    sp, __stack_top

    la    t0, __bss_start
    la    t1, __bss_end
clear_bss:
    bgeu  t0, t1, bss_done      # done when t0 reaches __bss_end
    sw    zero, 0(t0)
    addi  t0, t0, 4
    j     clear_bss
bss_done:

    call  main

    li    t0, 0xFFFF000C        # EXIT
    sw    a0, 0(t0)             # main's result is the exit code

    j     __text_end
