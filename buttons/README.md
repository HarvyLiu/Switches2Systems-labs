# buttons: count button presses, debounced (Part 29)

The program counts presses of BTN0 and shows the count in binary on
LEDs 0-7. BTN0 switches to ground, so `buttons.c` turns on its pull-up and
takes a 0 on pin 8 as "pressed" (negative logic). A real switch bounces:
for a few milliseconds after each press and release, its contacts open and
close again. So the loop reads the pin about once a millisecond and gives
each reading to a debounce filter, `debounce_step()` in `debounce.c`, which
decides when a press has really happened.

You run the program on the course's simulated board in the browser
(BoardRunner on the course page). Nothing here runs it.

| Step | You change | Check with |
|---|---|---|
| 1 | `debounce.c`: write the quiet time rule in `debounce_step` | `make test` |
| 2 | nothing: build the images and run them | `make`, then the course page's Check |

`debounce.c` says what to do in a comment that starts with `TODO`, and
`debounce.h` gives the rule.

## What is here

- `buttons.c`: `main`. It sets up the pins, then loops forever: read BTN0,
  feed the filter, show the count, wait with `delay(SAMPLE_COUNT)`.
- `debounce.h`, `debounce.c`: the debounce filter. Pure logic, with no
  registers, so it runs on your own computer too.
- `delay.h`, `delay.c`: the busy-wait delay from the gpio lab.
- `board.h`: the board's registers. `link.ld`, `start.s`: the finished ones
  from Part 17.
- `tests/test_debounce.c`: tests for `debounce.c`, built for this computer
  with the sanitizers. Each test feeds the filter a list of samples.
  `tests/check-volatile.sh`: checks that `delay()` keeps its counter in
  memory at -O2. `tools/showfunc.awk`: prints one function from a `.s` file.

## Make targets

- `make`: `buttons.text.bin` and `buttons.data.bin`, the two image files.
- `make dump`: the instructions of `main` and `delay`.
- `make asm`: `delay()` as gcc compiles it at -O2.
- `make test`: the debounce tests and the volatile check.
- `make clean`.
