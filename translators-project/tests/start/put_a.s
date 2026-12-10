# put_a.s: a main written by hand that calls putchar(65), which prints
# "A", then returns 42. putchar is in your crt0.s. main saves ra in its
# frame, as compiled code does, because the call overwrites ra.
    .text
    .globl main
main:
    addi  sp, sp, -16
    sw    ra, 12(sp)
    li    a0, 65
    call  putchar
    lw    ra, 12(sp)
    addi  sp, sp, 16
    li    a0, 42
    ret
