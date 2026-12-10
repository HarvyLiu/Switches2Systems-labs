# timers-fsm: the crossing light as a state table (Part 29)

The traffic light with a push button from Part 4, written in C as a state
table and run on the course's simulated board. Cars have red, amber and
green on LEDs 0-2; people crossing have red and green on LEDs 3 and 4;
BTN0 is the button. Each state is shown for a time measured with the
board timer, `MTIME_LO`, which counts microseconds since reset.

You run the program in the browser, in BoardRunner on the course page.
Nothing here runs it: `make test` checks the pure logic on your own
computer and looks at what gcc made of `wait_us()`.

| Step | You change | Check with |
|---|---|---|
| 1 | `timer.c`: write `elapsed()` | `make test-fsm` |
| 2 | `fsm.c`: fill in the red, red-and-amber and amber rows | `make test-fsm` |
| 3 | `fsm.c`: write `next_state()` | `make test-fsm` |
| 4 | `wait.c`: write `wait_us()` | `make asm`, `make test-poll` |
| 5 | nothing: build the images and run them | `make`, then **Check** on the course page |

Each file says what to do in a comment that starts with `TODO`.

## What is here

- `crossing.c`: `main`. It shows a state's lamps, waits, reads BTN0 and
  asks the table for the next state, forever.
- `fsm.h`, `fsm.c`: the lamps, the states, `struct state`, the table and
  `next_state()`.
- `timer.h`, `timer.c`: `elapsed()`, the time between two timer readings.
- `wait.h`, `wait.c`: `wait_us()`, a delay that polls the board timer.
- `board.h`: the board timer and GPIO registers (the course's register map).
- `link.ld`, `start.s`: the finished ones from Part 17.
- `tests/test_fsm.c`: tests for `timer.c` and `fsm.c`, built for this
  computer with the sanitizers. `tests/check-poll.sh`: the check on
  `wait_us()` at -O2. `tests/headers.c`: the headers compiled together.
  `tools/showfunc.awk`: prints one function from a `.s` file.

## The flags

The program is built with the Part 17 flags, `-march=rv32im_zicsr
-mabi=ilp32 -O2 -ffreestanding -nostdlib`, and `link.ld`. `make` writes
`crossing.text.bin` and `crossing.data.bin`: open both in BoardRunner.
