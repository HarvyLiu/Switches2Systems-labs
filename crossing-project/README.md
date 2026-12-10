# crossing-project: an interrupt-driven pedestrian crossing (Part 29)

The crossing light from Part 4 and your timers-fsm lab, finished: a button
that people press to cross, remembered until their walk begins, on the
course's simulated board. Cars have red, amber and green on LEDs 0-2;
people have red and green on LEDs 3 and 4; LED5 is lit while a request is
waiting. BTN0 is the button, and typing `p` in the terminal presses it too.

Nothing waits out a state. A timer interrupt every 10 ms moves the state machine on,
BTN0's interrupt turns its edges into presses, the UART's interrupt takes
the bytes you type, and `main` sleeps in `wfi` until there is a new state
to log over the UART.

You run the program in the browser, in BoardRunner on the course page.
Nothing here runs it: `make test` checks the pure logic on your own
computer.

| Checkpoint | You write | Check with |
|---|---|---|
| 1 | `fsm.c`: `crossing_tick()` and `crossing_press()` (the request latch) | `make test-fsm` |
| 2 | `debounce.c`: `debounce_edge()` and `debounce_tick()`; `crossing.c`: `on_button()` and `button_tick()` | `make test-debounce` |
| 3 | `log.c`: `log_line()`; `crossing.c`: the main loop | `make test-log`, `make test-gap` |
| end | nothing: build the images and run them | `make`, then **Check** on the course page |

Each place to write says what to do in a comment that starts with `TODO`.
After each checkpoint, `make` and run the images: the page says which of
its checks pass so far.

## What is here

- `crossing.c`: the handlers and `main`. The timer and UART handlers are
  done; you write the button's handler and the main loop.
- `fsm.h`, `fsm.c`: the lamps, the states, the table, and the tick and the
  press that drive it.
- `debounce.h`, `debounce.c`: the quiet-time rule for BTN0's edges.
- `log.h`, `log.c`: one line of the UART log.
- `ring.h`, `ring.c`: Part 19's ring buffer, finished, for the bytes you
  type.
- `board.h`: the board's registers (the course's register map). `csr.h`:
  Part 19's CSR helpers, with `irq_off()`, `irq_on()`, `MIE_MTIE` and
  `CAUSE_BOARD`, as in the interrupt-io lab.
- `link.ld`, `start.s`: the finished ones from Part 17. `trap.s`: Part 19's
  trap entry.
- `tests/test_fsm.c`, `tests/test_debounce.c`, `tests/test_log.c`: the
  tests, built for this computer with the sanitizers. `tests/headers.c`:
  the headers compiled together for the board. `tests/check-gap.sh`
  (`make test-gap`): reads `main` as gcc compiles it at `-O2` (`make asm`,
  with `tools/showfunc.awk`) and follows every path through it: interrupts
  must be off from the check to the `wfi`, and on again after it.

## The flags

The program is built with the Part 17 flags plus zicsr,
`-march=rv32im_zicsr -mabi=ilp32 -O2 -ffreestanding -nostdlib`, and
`link.ld`. `make` writes `crossing.text.bin` and `crossing.data.bin`: open
both in BoardRunner.
