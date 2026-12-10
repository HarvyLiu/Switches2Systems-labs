# decode-sum: add 1 + 2 + ... + 10 in a loop, the Part 6 way (x numbers only).
# covers: decode
# runs-in: control
# title: a Part 6 loop: 1 + 2 + ... + 10
# For emu-decode: addi, add and a bne that jumps backwards.
    addi x5, x0, 0        # x5: the sum so far
    addi x6, x0, 1        # x6: the next number to add
    addi x7, x0, 11       # x7: stop when x6 reaches 11
loop:
    add  x5, x5, x6       # sum = sum + next
    addi x6, x6, 1        # next = next + 1
    bne  x6, x7, loop     # back to loop until next is 11
# The PC is now one past the bne: the program has finished.
# expect: x5 = 55
# expect: x6 = 11
# expect: x7 = 11
