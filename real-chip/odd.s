# odd.s: a function that starts 2 bytes past a multiple of 4.
# With the C extension (IALIGN=16) an instruction may start on any 2-byte
# boundary, so calling odd_fn does not trap. irq.c calls it and prints its
# address.
    .section .text.odd, "ax"
    .option push
    .option rvc
    .balign 4
    c.nop                 # 2 bytes, so odd_fn starts at 4k+2
    .globl odd_fn
odd_fn:
    li    a0, 21          # fits c.li (6-bit signed immediate)
    ret                   # c.jr ra
    .option pop
