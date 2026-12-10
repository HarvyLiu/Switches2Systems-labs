# gpio: blink LED0 on the course's board (Part 29)

The course's board is the course machine with GPIO pins and a UART. LED0
is on pin 0: it lights while pin 0 is an output and drives 1. Here you
make it blink every 500 ms from C, built on your own computer and run on
the board in the browser.

| Step | You change | Check with |
|---|---|---|
| 1 | `pins.c`: `with_pin_set`, `with_pin_cleared` and `with_pin_toggled` | `make test-pins` |
| 2 | `delay.c`: make gcc -O2 keep the loop | `make asm`, `make test-volatile` |
| 3 | `blink.c`: make pin 0 an output, and pick `COUNT` | `make dump`, `make`, then BoardRunner on the course page |

Each file says what to do in a comment that starts with `TODO`.

## What is here

- `board.h`: the board's registers as C names (`GPIO_DIR`, `GPIO_OUT`, ...)
  and its wiring (`LED(n)`). The addresses and the GPIO registers are the
  course's own design.
- `blink.c`: `main`. It sets up pin 0 once, then flips it and waits,
  forever: a board program never ends.
- `pins.h`, `pins.c`: change one pin's bit in a register value. Pure
  logic, with no registers, so `make test` can run it on your own computer.
- `delay.h`, `delay.c`: a busy-wait delay.
- `link.ld`, `start.s`: the finished ones from Part 17.
- `tests/test_pins.c`: tests for `pins.c`, built for this computer with the
  sanitizers. `tests/check-volatile.sh`: the volatile check.
  `tools/showfunc.awk`: prints one function from a `.s` file.

## The commands

```
make                  build blink.text.bin and blink.data.bin
make OPT=-O0          the same at -O0 (run make clean first)
make dump             objdump -d of main, with_pin_toggled and delay
make asm              delay() as gcc compiles it at -O2
make test             the tests: test-pins and test-volatile
make clean            remove everything make built
```

Everything is built with the Part 17 flags and `-march=rv32im_zicsr`.
The board runs one instruction per microsecond (a course design: real
chips are not this regular), so `make dump` tells you how long the delay
takes. Open `blink.text.bin` and `blink.data.bin` in BoardRunner on the
course page and press Check.
