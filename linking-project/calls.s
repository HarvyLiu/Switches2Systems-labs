# calls.s: your hand-written RV32 functions. C calls them (checkpoint 1),
# they call C (checkpoint 2), and they share data with C (checkpoint 3).
# calls.h says what each one takes and returns, as C sees it.
#
# Give each function the four lines gcc gives its own functions:
#
#     .globl NAME
#     .type  NAME, @function
# NAME:
#     ...
#     .size  NAME, .-NAME
#
# Without .globl the name stays inside this file, and the tests' weak
# stand-in of the same name is linked instead.

    .text

# TODO (checkpoint 1): sum_words, mul_wide, sum9
# TODO (checkpoint 2): sum_squares, map_ints
# TODO (checkpoint 3): get_scale (lui with %hi, lw with %lo), bump_count
#                      (la), and the table asm_primes in .rodata
