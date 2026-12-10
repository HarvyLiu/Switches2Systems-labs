# start.s: the startup code. It runs before main, at 0x00010000, the first
# instruction of the program (link.ld puts .text.start first).
#
# TODO (startup): before main, set sp and zero .bss; after main, report
# its result to the exit device. Then make test-startup.

    .section .text.start, "ax"
    .globl _start
_start:
    # TODO 1. Set sp to __stack_top (from link.ld), before any C runs.

    # TODO 2. Zero .bss: store 0 to every word from __bss_start up to
    #    (not including) __bss_end. They are not in the image files.

    call  main

    # TODO 3. main's result is in a0. Store it to EXIT (0xFFFF000C) with sw.

    # If the machine is still running, end the way Part 6 programs do:
    # jump to one past the last instruction.
    j     __text_end
