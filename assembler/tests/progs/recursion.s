# recursion: two recursive functions that keep their state on the stack
# (emu-memory: the stack needs lw and sw, and fact needs mul): fact(10) and
# fib(12). Each call saves ra (and fib saves s0 and s1) in its own 16-byte
# frame, so the stack grows and shrinks.
# covers: memory
# title: recursive fact(10) and fib(12) on the stack
_start:
    li    a0, 10
    call  fact
    mv    s2, a0                # 10! = 3628800

    li    a0, 12
    call  fib
    mv    s3, a0                # fib(12) = 144
    j     end

# fact(n) = 1 if n <= 1, else n * fact(n - 1)
fact:
    li    t0, 1
    bgt   a0, t0, fact_rec
    li    a0, 1
    ret
fact_rec:
    addi  sp, sp, -16
    sw    ra, 12(sp)
    sw    a0, 8(sp)             # keep n for after the call
    addi  a0, a0, -1
    call  fact
    lw    t1, 8(sp)
    mul   a0, a0, t1
    lw    ra, 12(sp)
    addi  sp, sp, 16
    ret

# fib(n) = n if n < 2, else fib(n - 1) + fib(n - 2)
fib:
    li    t0, 2
    blt   a0, t0, fib_done
    addi  sp, sp, -16
    sw    ra, 12(sp)
    sw    s0, 8(sp)
    sw    s1, 4(sp)
    mv    s0, a0
    addi  a0, s0, -1
    call  fib
    mv    s1, a0                # fib(n - 1)
    addi  a0, s0, -2
    call  fib
    add   a0, a0, s1
    lw    s1, 4(sp)
    lw    s0, 8(sp)
    lw    ra, 12(sp)
    addi  sp, sp, 16
fib_done:
    ret
end:
# expect: s2 = 3628800
# expect: s3 = 144
# expect: s0 = 0
# expect: s1 = 0
# expect: sp = 0x00080000
