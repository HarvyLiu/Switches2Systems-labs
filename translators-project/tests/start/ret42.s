# ret42.s: a main written by hand, the smallest there is. With your
# crt0.s in front of it, the program must exit with status 42 and print
# nothing.
    .text
    .globl main
main:
    li    a0, 42
    ret
