# exit: the exit device (Part 17, the course's own design). Storing a word to
# EXIT (0xFFFF000C) stops the machine, and the word is the exit code. This is
# what start.s does with main's result. Here "main" works out 6 * 7, prints
# "exit 42", then stores the result to EXIT. The j end after it is for a
# machine without an exit device: there, the program finishes at the end of
# the text instead (the Part 6 stop rule).
# covers: exit
# title: the exit device: exit code 42
# status: exited 42
# console: "exit 42\n"
_start:
    call  main
    li    t0, 0xFFFF000C        # EXIT
    sw    a0, 0(t0)             # the machine stops here
    j     end

main:
    li    t1, 6
    li    t2, 7
    mul   a0, t1, t2
    li    t3, 0xFFFF0000        # CONSOLE_OUT
    la    t4, msg
print:
    lbu   t5, 0(t4)
    beqz  t5, printed
    sb    t5, 0(t3)
    addi  t4, t4, 1
    j     print
printed:
    ret
end:

.data
msg: .string "exit 42\n"
# expect: a0 = 42
