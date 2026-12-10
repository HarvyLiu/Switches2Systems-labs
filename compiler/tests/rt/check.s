# check.s: a helper the test programs call (course code; given).
#
#   int sp_aligned(void);
#
# returns 1 if sp is a multiple of 16 when it is called, else 0. The
# calling convention wants sp a multiple of 16 at every call; nothing on
# the course machine checks it, so the tests in tests/functions call this.

    .text
    .globl sp_aligned
sp_aligned:
    andi a0, sp, 15
    seqz a0, a0
    ret
