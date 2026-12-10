# device-interrupts: keys with the key interrupt (Part 19)

The Part 7 echo program asked the keyboard "is a key waiting?" over and
over. Here the keyboard interrupts the CPU instead. The interrupt handler
puts each key into a ring buffer, and `main` sleeps with `wfi` until a key
is there, prints it, and stops at Enter. The program's exit code is the
number of keys the handler had to drop because the ring was full.

You run the program in the browser simulator on the course page: your
own emulator (Parts 16 and 17) has no traps yet. The next chapter, the trap project, adds
them.

| Step | You change | Check with |
|---|---|---|
| 1 | `ring.c`: write `ring_put` and `ring_get` | `make test-ring` |
| 2 | `ring.h`: make `head`, `tail` and `buf` volatile | `make asm`, `make test-volatile` |
| 3 | nothing: build the images and run them | `make`, then the course page |

Each file says what to do in a comment that starts with `TODO`.

## What is here

- `keys.c`: `main` and `trap_handler`, the C side of the key interrupt.
- `trap.s`: the trap entry. It saves the caller-saved registers, calls
  `trap_handler`, restores them and returns with `mret`.
- `csr.h`: one-instruction helpers for the CSRs (`csrr`, `csrw`, `csrs`)
  and `wfi`.
- `ring.h`, `ring.c`: the ring buffer.
- `link.ld`, `start.s`: the finished ones from Part 17.
- `tests/test_ring.c`: tests for `ring.c`, built for this computer with the
  sanitizers. `tests/spin.c` and `tests/check-volatile.sh`: the volatile
  check. `tools/showfunc.awk`: prints one function from a `.s` file.

## The flags

Everything is built with `-march=rv32im_zicsr -mabi=ilp32`. The CSR
instructions are the Zicsr extension, and with plain `-march=rv32im` the
assembler stops with "extension `zicsr' required" (`make no-zicsr` shows
it). The rest are the Part 17 flags.
