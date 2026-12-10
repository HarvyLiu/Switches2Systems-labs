# loop: three loops (emu-control): a count-up loop, a count-down loop and
# two nested loops. Each one branches backwards.
# covers: control
# title: count-up, count-down and nested loops
    # 1 + 2 + ... + 100 into x5
    li    x5, 0
    li    x6, 1
    li    x7, 100
up:
    add   x5, x5, x6
    addi  x6, x6, 1
    ble   x6, x7, up            # ble is bge with the registers swapped

    # count 10 down to 0; x8 counts the passes
    li    x9, 10
    li    x8, 0
down:
    addi  x8, x8, 1
    addi  x9, x9, -1
    bnez  x9, down

    # 6 rows of 7: x13 counts the inner passes, 42 in all
    li    x13, 0
    li    x14, 0                # row
rows:
    li    x15, 0                # column
cols:
    addi  x13, x13, 1
    addi  x15, x15, 1
    li    x16, 7
    blt   x15, x16, cols
    addi  x14, x14, 1
    li    x16, 6
    blt   x14, x16, rows
# expect: x5 = 5050
# expect: x6 = 101
# expect: x8 = 10
# expect: x9 = 0
# expect: x13 = 42
# expect: x14 = 6
# expect: x15 = 7
