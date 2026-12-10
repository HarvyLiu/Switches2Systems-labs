# screen: the 32 x 32 framebuffer (emu-devices-project). Each pixel is a word
# 0x00RRGGBB at 0xFFFF8000 + (y * 32 + x) * 4. This draws a white top row, a
# red diagonal from (0, 0) to (31, 31), and a blue 4 x 4 square with its top
# left corner at (24, 4). The diagonal is drawn after the top row, so (0, 0)
# is red.
# covers: devices
# title: pixels on the 32 x 32 screen
_start:
    li    s0, 0xFFFF8000        # SCREEN
    # top row: 32 white pixels
    li    t0, 0x00FFFFFF
    li    t1, 0
    li    t2, 32
row:
    slli  t3, t1, 2
    add   t3, s0, t3
    sw    t0, 0(t3)
    addi  t1, t1, 1
    blt   t1, t2, row

    # diagonal: pixel (i, i) is i * 33 words in
    li    t0, 0x00FF0000
    li    t1, 0
diag:
    li    t4, 132               # 33 * 4 bytes
    mul   t3, t1, t4
    add   t3, s0, t3
    sw    t0, 0(t3)
    addi  t1, t1, 1
    blt   t1, t2, diag

    # blue square: rows 4..7, columns 24..27
    li    t0, 0x000000FF
    li    t5, 4                 # y
square_y:
    li    t6, 24                # x
square_x:
    slli  t3, t5, 5             # y * 32
    add   t3, t3, t6            # + x
    slli  t3, t3, 2             # * 4 bytes
    add   t3, s0, t3
    sw    t0, 0(t3)
    addi  t6, t6, 1
    li    t4, 28
    blt   t6, t4, square_x
    addi  t5, t5, 1
    li    t4, 8
    blt   t5, t4, square_y
# pixel: 0, 0 = 0x00ff0000
# pixel: 1, 0 = 0x00ffffff
# pixel: 31, 0 = 0x00ffffff
# pixel: 1, 1 = 0x00ff0000
# pixel: 31, 31 = 0x00ff0000
# pixel: 24, 4 = 0x000000ff
# pixel: 27, 7 = 0x000000ff
# pixel: 28, 7 = 0
# pixel: 5, 4 = 0
