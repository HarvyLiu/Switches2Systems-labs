# tests/tiny.s: the program inside tests/tiny.bin, a small image for the
# tests. It loads one word from .data and then loops. tiny.bin is kept as
# it is (make clean never deletes it); it was made once, in the course's
# Ubuntu 24.04 with esptool 4.7.0, with
#   riscv64-unknown-elf-gcc -march=rv32imc_zicsr -mabi=ilp32 -nostdlib -T ram.ld tests/tiny.s -o tiny.elf
#   esptool --chip esp32c3 elf2image -o tests/tiny.bin tiny.elf

    .section .text.start, "ax"
    .globl _start
_start:
    la    t0, word
    lw    t1, 0(t0)
1:  j     1b

    .section .data
    .globl word
word:
    .word 0x0badcafe
    .byte 1, 2, 3
