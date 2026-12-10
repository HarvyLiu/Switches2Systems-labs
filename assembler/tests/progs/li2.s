# li2.s: li values whose size is easy to get wrong. A label after each li
# shows where pass 1 put the next line, so the symbol table checks that
# pass 1 sizes each li as pass 2 expands it.
_start:
    li a0, 0xffffffff
after1:
    li a0, 0xfffff800
after2:
    li a0, 0xfffff7ff
after3:
    li a0, 4095
after4:
    li a0, 0x7fffffff
after5:
    li a0, -2147483648
after6:
    li a0, 0x00001000
end:
