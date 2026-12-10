# console: text on the console device (emu-devices-project). Storing a byte
# to CONSOLE_OUT (0xFFFF0000) prints it. This prints a string from the data,
# then the number 1234 in decimal (digits from remu by 10, printed in
# reverse order from a buffer), then a new line.
# covers: devices
# title: a string and a decimal number on the console
# console: "Hello from the console device!\nThe answer is 1234\n"
_start:
    li    s0, 0xFFFF0000        # CONSOLE_OUT
    la    a0, hello
    call  print_str
    li    a0, 1234
    call  print_uint
    li    t0, 10                # '\n'
    sb    t0, 0(s0)
    j     end

# print_str(a0 = address of a string ending in a 0 byte)
print_str:
    lbu   t0, 0(a0)
    beqz  t0, print_str_done
    sb    t0, 0(s0)
    addi  a0, a0, 1
    j     print_str
print_str_done:
    ret

# print_uint(a0): unsigned decimal
print_uint:
    la    t1, digits_end        # fill the buffer from its end
    li    t2, 10
print_uint_loop:
    remu  t3, a0, t2
    addi  t3, t3, 48            # '0' + digit
    addi  t1, t1, -1
    sb    t3, 0(t1)
    divu  a0, a0, t2
    bnez  a0, print_uint_loop
    mv    a0, t1
    j     print_str             # a tail call: print_str returns to our caller
end:

.data
hello:      .string "Hello from the console device!\nThe answer is "
digits:     .space 10
digits_end: .byte 0
