# start.s: the smallest startup: set sp, call main, report a0, stop.
    .section .text.start, "ax"
    .globl _start
_start:
    la    sp, __stack_top
    call  main
    li    t0, 0xFFFF000C
    sw    a0, 0(t0)
    j     __text_end
